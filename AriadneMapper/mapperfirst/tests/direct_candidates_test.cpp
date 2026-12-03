#include "montecarlo.h"
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;

    explicit Fixture(int count, int neighbors = 4) {
        env.cgra_len = 36;
        env.num_nodes = count;
        env.cgra_type.assign(36, std::vector<int>(36, MAXPENALTY));
        env.lspe.assign(36, 0);
        env.pe_mapping_list.assign(36, std::vector<int>(1, -1));
        env.op_mapping_list.assign(count, std::vector<int>(2, -1));
        for (int pe = 0; pe < 36; ++pe) {
            env.lspe[pe] = pe >= 24;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (neighbors == 4 && std::abs(dx) + std::abs(dy) > 1) continue;
                    const int destination = ((pe / 6 + dy + 6) % 6) * 6 + (pe % 6 + dx + 6) % 6;
                    env.cgra_type[pe][destination] = 1;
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
    void load(int pe, int instructions) { env.pe_mapping_list[pe][0] = instructions - 1; }
    bool allows(int pe) { return env._find_available_pe()[pe] == 1; }
};

void placed_children_on_full_pes() {
    Fixture fixture(5);
    for (int child = 1; child <= 4; ++child) {
        fixture.edge(0, child);
        fixture.place(child, child % 2 == 1 ? 24 : 29);
    }
    for (int pe : fixture.env.connectionPEs[24]) fixture.load(pe, 16);
    fixture.load(24, 15);
    require(fixture.allows(24), "Already placed children must not require free neighbor PEs");
    const auto& actions = fixture.env.legal_actions(PlacementMode::Direct);
    require(std::find(actions.actions.begin(), actions.actions.end(), 24) != actions.actions.end(),
            "The recovered candidate must reach the MCTS action list");
}

void unplaced_children_can_share_a_pe() {
    Fixture fixture(4);
    for (int child = 1; child <= 3; ++child) fixture.edge(0, child);
    for (int pe = 0; pe < 36; ++pe) fixture.load(pe, 16);
    fixture.load(7, 12); // Source plus three children can all fit on PE 7.
    require(fixture.allows(7), "Multiple unplaced children may share one local PE");
}

void full_candidate_is_rejected() {
    Fixture fixture(1);
    fixture.load(7, 16);
    require(!fixture.allows(7), "The destination PE capacity must remain enforced");
}

void placed_parent_and_child_connections_are_enforced() {
    Fixture fixture(3);
    fixture.env.current_node = 1;
    fixture.edge(0, 1);
    fixture.edge(1, 2);
    fixture.place(0, 0);
    fixture.place(2, 1);
    require(fixture.allows(0), "A directly connected parent and child must remain legal");
    require(!fixture.allows(2), "A nonadjacent placed parent must reject the candidate");
    require(!fixture.allows(6), "A nonadjacent placed child must reject the candidate");
}

void every_placed_parent_is_checked() {
    Fixture fixture(4);
    fixture.env.current_node = 1;
    fixture.edge(0, 1);
    fixture.edge(3, 1);
    fixture.place(0, 0);
    fixture.place(3, 12);
    require(fixture.allows(6), "Candidate must be allowed when connected to both parents");
    require(!fixture.allows(0), "Connection to the first parent alone is insufficient");
}

void memory_pe_restriction(int opcode) {
    Fixture fixture(1);
    fixture.nodes[0]->node_type = opcode;
    const auto candidates = fixture.env._find_available_pe();
    for (int pe = 0; pe < 36; ++pe) {
        require(candidates[pe] == (pe >= 24), "Load/store must remain restricted to memory PEs");
    }
}

void weighted_capacity_is_enforced() {
    Fixture fixture(1);
    fixture.nodes[0]->clusterWeight = 3;
    fixture.load(0, 13);
    fixture.load(1, 14);
    require(fixture.allows(0), "A weight-three operation fits exactly at capacity 16");
    require(!fixture.allows(1), "A weight-three operation must not exceed capacity 16");
}

void replay_sat_placement(const std::string& path) {
    std::ifstream input(path);
    require(input.is_open(), "Cannot open SAT placement fixture: " + path);
    int neighbors, count, edge_count;
    require(bool(input >> neighbors >> count >> edge_count), "Invalid SAT fixture header");
    require((neighbors == 4 || neighbors == 8) && count > 0 && edge_count >= 0, "Invalid SAT fixture dimensions");
    Fixture fixture(count, neighbors);
    std::vector<int> placement(count);
    for (int node = 0; node < count; ++node) {
        require(bool(input >> fixture.nodes[node]->node_type >> placement[node]), "Missing SAT node");
        require(placement[node] >= 0 && placement[node] < 36, "Invalid SAT PE");
    }
    for (int edge = 0; edge < edge_count; ++edge) {
        int source, target;
        require(bool(input >> source >> target), "Missing SAT dependency");
        require(source >= 0 && source < count && target >= 0 && target < count, "Invalid SAT dependency");
        fixture.edge(source, target);
    }
    int rejected = 0;
    for (int node = 0; node < count; ++node) {
        fixture.env.current_node = node;
        const int pe = placement[node];
        if (!fixture.allows(pe)) {
            std::cout << "SAT replay rejected node " << node << " at PE " << pe << '\n';
            ++rejected;
        }
        require(fixture.env.pe_mapping_list[pe][0] < 15, "SAT fixture exceeds PE capacity");
        fixture.place(node, pe);
        ++fixture.env.pe_mapping_list[pe][0];
    }
    require(rejected == 0, "SAT placement has " + std::to_string(rejected) + " incorrectly rejected direct candidates");
    std::cout << "PASS SAT replay " << count << " nodes / " << neighbors << " neighbors\n";
}
} // namespace

int main(int argc, char** argv) {
    int passed = 0, failed = 0;
    const auto check = [&](const std::string& name, const auto& test) {
        try {
            test();
            ++passed;
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "FAIL " << name << ": " << error.what() << '\n';
        }
    };
    check("placed children on full PEs", placed_children_on_full_pes);
    check("unplaced children share a PE", unplaced_children_can_share_a_pe);
    check("full destination capacity", full_candidate_is_rejected);
    check("parent and child connectivity", placed_parent_and_child_connections_are_enforced);
    check("all parent connectivity", every_placed_parent_is_checked);
    check("load memory PE", [] { memory_pe_restriction(24); });
    check("store memory PE", [] { memory_pe_restriction(25); });
    check("weighted capacity", weighted_capacity_is_enforced);
    for (int index = 1; index < argc; ++index) {
        check(argv[index], [&] { replay_sat_placement(argv[index]); });
    }
    std::cout << "RESULT passed=" << passed << " failed=" << failed << '\n';
    return failed == 0 ? 0 : 1;
}
