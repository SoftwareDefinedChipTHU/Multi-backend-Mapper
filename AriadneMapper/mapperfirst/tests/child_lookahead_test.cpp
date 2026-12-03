#include "montecarlo.h"
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;
    explicit Fixture(int count, int neighbors = 4, int side = 6) {
        const int pes = side * side;
        env.child_lookahead = true;
        env.cgra_len = pes;
        env.num_nodes = count;
        env.cgra_type.assign(pes, std::vector<int>(pes, MAXPENALTY));
        env.lspe.assign(pes, 0);
        env.pe_mapping_list.assign(pes, std::vector<int>(1, -1));
        env.op_mapping_list.assign(count, std::vector<int>(2, -1));
        for (int pe = 0; pe < pes; ++pe) {
            env.lspe[pe] = pe >= pes - 2 * side;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (neighbors == 4 && std::abs(dx) + std::abs(dy) > 1) continue;
                    const int target = ((pe / side + dy + side) % side) * side
                        + (pe % side + dx + side) % side;
                    env.cgra_type[pe][target] = 1;
                }
            }
        }
        env.constructConnectionPE();
        for (int index = 0; index < count; ++index) {
            auto node = std::make_unique<TaskNode>();
            node->name = index;
            node->op_num = index;
            node->node_type = 0;
            node->clusterWeight = 1;
            env.opnodes_list.push_back(node.get());
            nodes.push_back(std::move(node));
        }
    }
    void edge(int source, int target) {
        nodes[source]->child_nodes.push_back(nodes[target].get());
        nodes[target]->parent_nodes.push_back(nodes[source].get());
    }
    void place(int node, int pe) { env.op_mapping_list[node] = {0, pe}; }
    void load(int pe, int count) { env.pe_mapping_list[pe][0] = count - 1; }
    bool prefers(int action) { return env.preserves_child_domains(action); }
    void fill() { for (int pe = 0; pe < env.cgra_len; ++pe) load(pe, 16); }
};

void children_can_share_one_pe() {
    Fixture fixture(4);
    for (int child = 1; child <= 3; ++child) fixture.edge(0, child);
    fixture.fill();
    fixture.load(7, 12);
    require(fixture.prefers(7), "Three children fit together after the current operation");
}

void placed_children_require_no_new_slots() {
    Fixture fixture(5);
    for (int child = 1; child <= 4; ++child) {
        fixture.edge(0, child);
        fixture.place(child, child % 2 == 1 ? 24 : 29);
    }
    fixture.fill();
    fixture.load(24, 15);
    require(fixture.prefers(24), "Placed children must not consume future capacity");
}

void empty_common_neighborhood() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(2, 1);
    fixture.place(2, 12);
    require(fixture.prefers(0), "A common child position on PE 6 must be retained");
    require(!fixture.prefers(21), "Separated parents have no common direct child position");
}

void future_store_needs_memory_pe() {
    Fixture fixture(4);
    fixture.edge(0, 1);
    fixture.edge(2, 1);
    fixture.edge(3, 1);
    fixture.nodes[1]->node_type = 25;
    fixture.place(2, 20);
    fixture.place(3, 13);
    require(!fixture.prefers(19), "Only common PE 19 cannot execute a store");
}

void child_competition_uses_subsets() {
    Fixture fixture(7);
    for (int child = 1; child <= 3; ++child) fixture.edge(0, child);
    fixture.edge(4, 1);
    fixture.edge(5, 2);
    fixture.edge(6, 3);
    fixture.place(4, 12);
    fixture.place(5, 12);
    fixture.place(6, 2);
    fixture.fill();
    fixture.load(0, 15);
    fixture.load(6, 15);
    fixture.load(1, 13);
    // Child 1 and 2 compete for one slot on PE 6; child 3 has three slots
    // on PE 1. Aggregate free capacity is enough but that subset is not.
    require(!fixture.prefers(0), "A subset of children competes for insufficient capacity");
    fixture.load(6, 14);
    require(fixture.prefers(0), "Two children can share PE 6 when two slots remain");
}

void projected_source_capacity_is_counted() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(0, 2);
    fixture.fill();
    fixture.load(7, 14);
    require(!fixture.prefers(7), "Current operation consumes one of the two remaining slots");
    fixture.load(7, 13);
    require(fixture.prefers(7), "Current operation plus two children fit in three slots");
}

void placed_successor_uses_incoming_direction() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(1, 2);
    fixture.place(2, 2);
    fixture.env.cgra_type.assign(36, std::vector<int>(36, MAXPENALTY));
    for (int pe = 0; pe < 36; ++pe) fixture.env.cgra_type[pe][pe] = 1;
    fixture.env.cgra_type[0][1] = 1;
    fixture.env.cgra_type[1][2] = 1;
    fixture.env.constructConnectionPE();
    require(fixture.prefers(0), "Child PE 1 can receive from PE 0 and send to PE 2");
    fixture.env.cgra_type[1][2] = MAXPENALTY;
    fixture.env.cgra_type[2][1] = 1;
    fixture.env.constructConnectionPE();
    require(!fixture.prefers(0), "Reverse connection cannot replace a required outgoing connection");
}

void all_risky_actions_remain_legal() {
    Fixture fixture(2);
    fixture.edge(0, 1);
    fixture.nodes[1]->node_type = 24;
    fixture.fill();
    fixture.load(14, 15); // The sole candidate is far from every memory PE.
    const auto& available = fixture.env.legal_actions(PlacementMode::Direct);
    require(available.status == MappingStatus::Running && available.actions == std::vector<int>{14},
            "Lookahead must not convert an existing direct action to Blocked");
    require(available.preferred_actions.empty() && available.selection_actions() == available.actions,
            "When every action is risky, selection must fall back to legal actions");
}

void switched_off_preserves_legal_actions() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(2, 1);
    fixture.place(2, 12);
    const auto enabled = fixture.env.legal_actions(PlacementMode::Direct);
    require(!enabled.preferred_actions.empty() && enabled.preferred_actions.size() < enabled.actions.size(),
            "Fixture must distinguish preferred actions from legal actions");
    fixture.env.child_lookahead = false;
    fixture.env.invalidate_legal_actions();
    const auto disabled = fixture.env.legal_actions(PlacementMode::Direct);
    require(disabled.actions == enabled.actions && disabled.preferred_actions.empty(),
            "Switch must leave the original legal action list intact");
}

void cloning_retains_option_and_cached_preferences() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(2, 1);
    fixture.place(2, 12);
    const auto available = fixture.env.legal_actions(PlacementMode::Direct);
    std::unique_ptr<Env> clone(fixture.env.envCopy());
    require(clone->child_lookahead && clone->legal_actions(PlacementMode::Direct).preferred_actions == available.preferred_actions,
            "Option and preferred action cache must survive cloning");
    fixture.env.child_lookahead = false;
    require(!fixture.env.envCompare(clone.get()), "Different lookahead options must compare unequal");
}

void routed_actions_do_not_use_direct_lookahead() {
    Fixture fixture(3);
    fixture.edge(0, 1);
    fixture.edge(2, 1);
    fixture.place(2, 12);
    const auto& available = fixture.env.legal_actions(PlacementMode::Routed);
    require(available.preferred_actions.empty() && available.actions.size() == 36,
            "Routed mode must retain its original candidates");
}

void expansion_explores_preferred_then_remaining() {
    auto fixture = std::make_unique<Fixture>(3);
    fixture->edge(0, 1);
    fixture->edge(2, 1);
    fixture->place(2, 12);
    auto owned = fixture->env.envCopy();
    MonteCarloTreeSearch search(new Node(owned));
    const auto available = owned->legal_actions(PlacementMode::Direct);
    for (std::size_t index = 0; index < available.actions.size(); ++index) {
        Node* child = search.EXPAND(search.root, PlacementMode::Direct);
        require(child != nullptr, "Every legal action must eventually remain expandable");
        const int action = search.root->action.back();
        if (index < available.preferred_actions.size()) {
            require(std::find(available.preferred_actions.begin(), available.preferred_actions.end(), action) != available.preferred_actions.end(),
                    "Expansion must try preferred actions first");
        }
    }
    require(search.EXPAND(search.root, PlacementMode::Direct) == nullptr, "Actions must not expand twice");
    for (std::size_t index = 0; index < search.root->children.size(); ++index) {
        const int action = search.root->action[index];
        search.root->children[index]->reward = std::find(available.preferred_actions.begin(), available.preferred_actions.end(), action)
            != available.preferred_actions.end() ? -100 : 100;
    }
    const auto committed = search.BESTCHILD(search.root, 0, &available.preferred_actions);
    require(std::find(available.preferred_actions.begin(), available.preferred_actions.end(), committed.action) != available.preferred_actions.end(),
            "Final commitment must prefer a domain-preserving action");
}

void pe63_mask_and_capacity_are_supported() {
    Fixture fixture(2, 4, 8);
    fixture.edge(0, 1);
    fixture.fill();
    fixture.load(63, 14);
    require(fixture.prefers(63), "Bit 63 must preserve one slot for a colocated child");
}

void high_pe_memory_and_clone_are_supported() {
    for (int side : {9, 10, 12}) {
        Fixture fixture(2, 4, side);
        const int last = side * side - 1;
        fixture.edge(0, 1);
        fixture.nodes[1]->node_type = 25;
        fixture.fill();
        fixture.load(last, 14);
        const auto available = fixture.env.legal_actions(PlacementMode::Direct);
        require(available.actions == std::vector<int>{last} && available.preferred_actions == available.actions,
                "High PE must retain a slot for its future store");
        std::unique_ptr<Env> clone(fixture.env.envCopy());
        require(clone->legal_actions(PlacementMode::Direct).preferred_actions == available.preferred_actions,
                "Cached high-PE preference must survive cloning");
        fixture.env.lspe[last] = 0;
        fixture.env.constructConnectionPE();
        require(!fixture.prefers(last), "High PE outside the memory mask cannot execute a store");
    }
}

void directed_connections_across_three_words() {
    Fixture fixture(3, 4, 12);
    fixture.edge(0, 1);
    fixture.edge(1, 2);
    fixture.place(2, 130);
    fixture.env.cgra_type.assign(144, std::vector<int>(144, MAXPENALTY));
    for (int pe = 0; pe < 144; ++pe) fixture.env.cgra_type[pe][pe] = 1;
    fixture.env.cgra_type[0][64] = 1;
    fixture.env.cgra_type[64][130] = 1;
    fixture.env.constructConnectionPE();
    fixture.fill();
    fixture.load(0, 15);
    fixture.load(64, 15);
    require(fixture.prefers(0), "Cross-word directed path must retain the child domain on PE 64");
    fixture.env.cgra_type[64][130] = MAXPENALTY;
    fixture.env.cgra_type[130][64] = 1;
    fixture.env.constructConnectionPE();
    require(!fixture.prefers(0), "Reversed high-PE edge cannot replace the required child-to-successor edge");
}

void capacity_union_across_word_boundaries() {
    Fixture fixture(4, 4, 12);
    for (int child = 1; child <= 3; ++child) fixture.edge(0, child);
    fixture.env.cgra_type.assign(144, std::vector<int>(144, MAXPENALTY));
    for (int pe = 0; pe < 144; ++pe) fixture.env.cgra_type[pe][pe] = 1;
    fixture.env.cgra_type[63][64] = 1;
    fixture.env.cgra_type[63][128] = 1;
    fixture.env.constructConnectionPE();
    fixture.fill();
    fixture.load(63, 15);
    fixture.load(64, 15);
    fixture.load(128, 15);
    require(!fixture.prefers(63), "Three children cannot fit in two slots across PE 64 and PE 128");
    fixture.load(128, 14);
    require(fixture.prefers(63), "Three children fit when the high-word union has three slots");
}

void high_pe_weighted_capacity_is_checked() {
    Fixture fixture(2, 4, 10);
    fixture.edge(0, 1);
    fixture.nodes[1]->clusterWeight = 2;
    fixture.fill();
    fixture.load(99, 13);
    require(fixture.prefers(99), "High-PE child with weight two fits in two residual slots");
    fixture.load(99, 14);
    require(!fixture.prefers(99), "Weighted filtering must clear an insufficient high-PE bit");
}

void large_array_risky_candidates_still_fall_back() {
    Fixture fixture(2, 4, 9);
    fixture.edge(0, 1);
    fixture.fill();
    fixture.load(80, 15);
    const auto available = fixture.env.legal_actions(PlacementMode::Direct);
    require(available.status == MappingStatus::Running && available.actions == std::vector<int>{80},
            "A legal high-PE action must remain available even when no future child slot remains");
    require(available.preferred_actions.empty() && available.selection_actions() == available.actions,
            "Large arrays must retain all-risky fallback");
    fixture.env.child_lookahead = false;
    fixture.env.invalidate_legal_actions();
    require(fixture.env.legal_actions(PlacementMode::Direct).actions == available.actions,
            "Switch off must preserve high-PE legality");
}

void replay_sat_placement(const std::string& path) {
    std::ifstream input(path);
    require(input.is_open(), "Cannot read SAT fixture");
    int neighbors, count, edge_count;
    require(bool(input >> neighbors >> count >> edge_count), "Invalid SAT fixture header");
    Fixture fixture(count, neighbors);
    std::vector<int> placement(count);
    for (int node = 0; node < count; ++node) {
        require(bool(input >> fixture.nodes[node]->node_type >> placement[node]), "Missing SAT placement");
    }
    for (int edge = 0; edge < edge_count; ++edge) {
        int source, target;
        require(bool(input >> source >> target), "Missing SAT dependency");
        fixture.edge(source, target);
    }
    for (int node = 0; node < count; ++node) {
        fixture.env.current_node = node;
        fixture.env.invalidate_legal_actions();
        const auto& available = fixture.env.legal_actions(PlacementMode::Direct);
        const int pe = placement[node];
        require(std::find(available.actions.begin(), available.actions.end(), pe) != available.actions.end(),
                "SAT replay rejected an actually legal placement");
        require(std::find(available.preferred_actions.begin(), available.preferred_actions.end(), pe) != available.preferred_actions.end(),
                "SAT replay incorrectly downgraded a completion-preserving placement");
        fixture.place(node, pe);
        ++fixture.env.pe_mapping_list[pe][0];
    }
    std::cout << "SAT replay " << count << " nodes / " << neighbors << " neighbors\n";
}
} // namespace

int main(int argc, char** argv) {
    int passed = 0, failed = 0;
    const auto check = [&](const char* name, const auto& test) {
        try {
            test();
            ++passed;
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << name << ": " << error.what() << '\n';
        }
    };
    check("children share a PE", children_can_share_one_pe);
    check("placed children consume no future slots", placed_children_require_no_new_slots);
    check("common neighborhood", empty_common_neighborhood);
    check("future memory restriction", future_store_needs_memory_pe);
    check("subset capacity competition", child_competition_uses_subsets);
    check("hypothetical source capacity", projected_source_capacity_is_counted);
    check("directed successor connection", placed_successor_uses_incoming_direction);
    check("all risky actions remain Running", all_risky_actions_remain_legal);
    check("switch off leaves legality unchanged", switched_off_preserves_legal_actions);
    check("clone option and cached preferences", cloning_retains_option_and_cached_preferences);
    check("routed mode unchanged", routed_actions_do_not_use_direct_lookahead);
    check("expansion and commitment preference", expansion_explores_preferred_then_remaining);
    check("64-PE highest bit", pe63_mask_and_capacity_are_supported);
    check("81/100/144-PE memory, clone and cache rebuild", high_pe_memory_and_clone_are_supported);
    check("144-PE directed multiword intersection", directed_connections_across_three_words);
    check("PE 63/64/128 capacity union", capacity_union_across_word_boundaries);
    check("100-PE weighted capacity", high_pe_weighted_capacity_is_checked);
    check("81-PE risky fallback and switch off", large_array_risky_candidates_still_fall_back);
    for (int index = 1; index < argc; ++index) {
        check(argv[index], [&] { replay_sat_placement(argv[index]); });
    }
    std::cout << "RESULT passed=" << passed << " failed=" << failed << '\n';
    return failed == 0 ? 0 : 1;
}
