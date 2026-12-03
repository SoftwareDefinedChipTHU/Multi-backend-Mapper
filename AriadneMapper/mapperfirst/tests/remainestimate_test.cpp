#include "frontier_guard.h"
#include "auto_b.h"
#include "commit_fallback.h"
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;
    Fixture(int count = 4, int pes = 4, int capacity = 2) {
        env.cgra_len = pes; env.upper = capacity; env.num_nodes = count;
        env.cgra_type.assign(pes, std::vector<int>(pes, MAXPENALTY));
        env.lspe.assign(pes, 0);
        env.pe_mapping_list.assign(pes, std::vector<int>{capacity - 1});
        env.op_mapping_list.assign(count, std::vector<int>{-1, -1});
        env.frontier_guard = env.commit_fallback = true;
        env.maxInst = capacity - 1;
        for (int pe = 0; pe < pes; ++pe) env.cgra_type[pe][pe] = 1;
        for (int op = 0; op < count; ++op) {
            nodes.emplace_back(new TaskNode());
            nodes.back()->op_num = nodes.back()->name = op;
            nodes.back()->clusterWeight = 1;
            nodes.back()->node_type = 0;
            nodes.back()->inner = 0;
            env.opnodes_list.push_back(nodes.back().get());
        }
    }
    void edge(int source, int target) {
        nodes[source]->child_nodes.push_back(nodes[target].get());
        nodes[target]->parent_nodes.push_back(nodes[source].get());
    }
    void link(int source, int target) { env.cgra_type[source][target] = 1; }
    void bidirectional(int a, int b) { link(a, b); link(b, a); }
    void free(int pe, int slots) { env.pe_mapping_list[pe][0] = env.upper - slots - 1; }
    void place(int op, int pe) { env.op_mapping_list[op] = {0, pe}; }
    void ready() { env.constructConnectionPE(); }
    void bottleneck() {
        place(0, 0); place(1, 0); free(1, 1); free(2, 2);
        bidirectional(0, 1); bidirectional(1, 2);
        edge(0, 2); edge(3, 1); ready();
    }
};

void joint_shortage_and_switch() {
    Fixture f; f.bottleneck();
    require(ariadne::frontier::check(f.env).status == ariadne::frontier::Status::Pass,
            "Legacy individual domains should pass this joint bottleneck");
    f.env.remainestimate = true;
    const auto r = ariadne::frontier::check(f.env);
    require(r.reason == ariadne::frontier::Reason::BottleneckCapacity &&
            r.remainder.gate == std::vector<int>{1} && r.remainder.capacity == 1 &&
            r.remainder.demand == 2 && r.remainder.slack == -1,
            "Two independent values competing for one slot were not rejected");
}
void exact_fit_and_score() {
    Fixture f(4, 4, 4); f.bottleneck(); f.free(1, 2); f.env.remainestimate = true;
    const auto exact = ariadne::frontier::check(f.env);
    require(exact.status == ariadne::frontier::Status::Pass && exact.remainder.slack == 0 &&
            exact.remainder.risk == 1.0, "Exact-fit capacity must remain legal");
    f.free(1, 3);
    require(ariadne::remain::estimate(f.env).risk == 0.5,
            "One spare slot must reduce the bounded risk to one half");
    require(ariadne::remain::adjust_reward(f.env, 3.0) == 2.5,
            "Slack score did not affect reward by the documented amount");
}
void real_commit_rejection_and_rollback() {
    Fixture f(5, 4, 3); f.place(0, 0); f.place(1, 0); f.env.current_node = 2;
    f.free(0, 1); f.free(1, 1); f.free(2, 2);
    f.bidirectional(0, 1); f.bidirectional(1, 2); f.edge(0, 3); f.edge(4, 1); f.ready();
    f.env.remainestimate = true;
    std::unique_ptr<Env> before(f.env.envCopy());
    std::mt19937 random(7);
    const auto r = ariadne::commit::try_actions(f.env, 0, PlacementMode::Direct,
        {{2, PlacementMode::Direct, 10.0}}, true, random);
    require(r.state && r.action == 2 && r.mode == PlacementMode::Direct &&
            r.guard_bottleneck == 2 && r.rejected == 2 && r.attempts == 3 && r.routing_attempts == 1,
            "Real commit did not reject Direct then Routed bottlenecks and recover on another PE");
    require(f.env.envCompare(before.get()) && f.env.alias == before->alias &&
            r.state->current_routepe.empty(), "Rejected capacity trials leaked state or routes");
}
void fanout_sharing() {
    Fixture f; f.place(0, 0); f.place(1, 0); f.free(1, 1); f.free(2, 2);
    f.bidirectional(0, 1); f.bidirectional(1, 2); f.edge(0, 2); f.edge(0, 3); f.ready();
    const auto r = ariadne::remain::estimate(f.env);
    require(!r.insufficient && r.demand == 1, "Same-source fanout was counted twice");
}
void shared_compute_receives_and_sends() {
    Fixture f(3); f.place(0, 0); f.place(1, 0); f.free(1, 1); f.free(2, 2);
    f.bidirectional(0, 1); f.bidirectional(1, 2); f.edge(0, 2); f.edge(2, 1); f.ready();
    require(!ariadne::remain::estimate(f.env).insufficient,
            "A compute in the gate was counted separately for its input and output");
}
void aliases_are_optimistic_bypasses() {
    Fixture f; f.bottleneck(); f.env.alias[0] = {2}; f.free(2, 1);
    require(!ariadne::remain::estimate(f.env).insufficient,
            "An existing outside copy was charged another mandatory forwarding");
    f.env.alias[0] = {0};
    require(ariadne::remain::estimate(f.env).insufficient,
            "A duplicate source-PE entry was mistaken for an outside alias");
}
void consumers_share_one_producer() {
    Fixture f(3); f.place(0, 0); f.place(1, 0); f.free(1, 1); f.free(2, 2);
    f.bidirectional(0, 1); f.bidirectional(1, 2); f.edge(2, 0); f.edge(2, 1); f.ready();
    require(!ariadne::remain::estimate(f.env).insufficient,
            "One producer feeding two consumers was charged twice");
}
void endpoints_share_gate() {
    Fixture f; f.place(0, 0); f.place(1, 3); f.free(1, 1); f.free(2, 2);
    f.bidirectional(0, 1); f.bidirectional(3, 1); f.bidirectional(1, 2);
    f.edge(0, 2); f.edge(3, 1); f.ready();
    require(ariadne::remain::estimate(f.env).insufficient,
            "Different full endpoints competing for one gate were checked separately");
}
void directed_entry_and_exit() {
    Fixture f; f.place(0, 0); f.place(1, 0); f.free(1, 1); f.free(2, 1); f.free(3, 2);
    f.link(0, 1); f.link(1, 3); f.link(3, 2); f.link(2, 0);
    f.edge(0, 2); f.edge(3, 1); f.ready();
    require(!ariadne::remain::estimate(f.env).insufficient,
            "Independent directed entrance and exit capacities were merged incorrectly");
}
void arbitrary_pe_count_and_order() {
    Fixture f(4, 144); f.place(0, 130); f.place(1, 130); f.free(119, 1); f.free(120, 2);
    f.bidirectional(130, 119); f.bidirectional(119, 120); f.edge(0, 2); f.edge(3, 1); f.ready();
    std::swap(f.env.opnodes_list[0], f.env.opnodes_list[3]);
    const auto r = ariadne::remain::estimate(f.env);
    require(r.insufficient && r.gate == std::vector<int>{119},
            "144 PE support or operation-number indexing failed");
}
void copy_readonly_and_bounds() {
    Fixture f; f.bottleneck();
    require(!f.env.remainestimate, "New switch must default off");
    const auto off = ariadne::reward_b::conservative_bounds(f.env, 1, 1, 1);
    f.env.remainestimate = true;
    std::unique_ptr<Env> copy(f.env.envCopy());
    ariadne::remain::estimate(f.env);
    require(copy->remainestimate && f.env.envCompare(copy.get()) && copy->alias == f.env.alias,
            "Read-only estimate mutated Env or a copy lost the switch");
    const auto on = ariadne::reward_b::conservative_bounds(f.env, 1, 1, 1);
    require(on.lower == off.lower - 1 && on.width == off.width + 1 && on.upper == off.upper,
            "LOWQ autoB did not include the new bounded penalty");
    f.env.high_quality = true;
    const auto high_on = ariadne::reward_b::conservative_bounds(f.env, 1, 1, 1);
    f.env.remainestimate = false;
    const auto high_off = ariadne::reward_b::conservative_bounds(f.env, 1, 1, 1);
    require(high_on.width == high_off.width + 1, "HIGHQ autoB range not expanded");
    require(!f.env.envCompare(copy.get()), "State comparison ignored remainestimate");
    Env unsupported;
    require(ariadne::remain::adjust_reward(unsupported, -3.25) == -3.25,
            "Disabled reward path must not inspect topology or change its value");
}

// Independent completion oracle: enumerate compute placements and all simple
// paths, maintaining a per-source forwarding-copy ledger. It can share a
// multicast prefix and can receive at a full existing consumer.
bool completion_exists(const Env& env) {
    auto placement = env.op_mapping_list;
    std::vector<int> load;
    for (const auto& pe : env.pe_mapping_list) load.push_back(pe[0] + 1);
    std::vector<std::pair<int, int>> edges;
    for (const auto* op : env.opnodes_list) for (const auto* target : op->child_nodes)
        edges.emplace_back(op->op_num, target->op_num);
    std::map<int, std::set<int>> aliases;
    for (const auto& a : env.alias) aliases[a.first].insert(a.second.begin(), a.second.end());
    std::function<bool(std::size_t)> route;
    route = [&](std::size_t index) {
        if (index == edges.size()) return true;
        const int source = edges[index].first, target = edges[index].second;
        const int origin = placement[source][1], sink = placement[target][1];
        if (origin == sink || aliases[source].count(sink)) return route(index + 1);
        std::vector<int> starts{origin};
        starts.insert(starts.end(), aliases[source].begin(), aliases[source].end());
        std::vector<bool> visited(env.cgra_len, false);
        std::function<bool(int)> path = [&](int at) {
            if (at == sink) return route(index + 1);
            visited[at] = true;
            for (int next = 0; next < env.cgra_len; ++next) {
                if (visited[next] || env.cgra_type[at][next] >= MAXPENALTY) continue;
                const bool add = next != sink && next != origin && !aliases[source].count(next);
                if (add && load[next] >= env.upper) continue;
                if (add) { ++load[next]; aliases[source].insert(next); }
                const bool found = path(next);
                if (add) { --load[next]; aliases[source].erase(next); }
                if (found) { visited[at] = false; return true; }
            }
            visited[at] = false;
            return false;
        };
        for (int start : starts) if (path(start)) return true;
        return false;
    };
    std::function<bool(int)> place = [&](int op) {
        if (op == env.num_nodes) return route(0);
        if (placement[op][1] >= 0) return place(op + 1);
        for (int pe = 0; pe < env.cgra_len; ++pe) if (load[pe] < env.upper) {
            placement[op][1] = pe; ++load[pe];
            const bool found = place(op + 1);
            --load[pe]; placement[op][1] = -1;
            if (found) return true;
        }
        return false;
    };
    return place(0);
}
void exhaustive_small_completions() {
    int checked = 0, feasible = 0, rejected = 0;
    for (int pattern = 0; pattern < 5; ++pattern)
    for (unsigned links = 0; links < 64; ++links)
    for (int load1 = 0; load1 <= 2; ++load1)
    for (int load2 = 0; load2 <= 2; ++load2) {
        Fixture f(4, 3); f.place(0, 0); f.place(1, 0);
        f.free(1, 2 - load1); f.free(2, 2 - load2);
        unsigned bit = 0;
        for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) if (a != b) {
            if (links & (1u << bit)) f.link(a, b);
            ++bit;
        }
        if (pattern == 0) { f.edge(0, 2); f.edge(3, 1); }
        if (pattern == 1) { f.edge(0, 2); f.edge(0, 3); }
        if (pattern == 2) { f.edge(0, 2); f.edge(2, 1); }
        if (pattern == 3) { f.edge(2, 0); f.edge(3, 1); }
        if (pattern == 4) { f.edge(2, 0); f.edge(2, 1); }
        f.ready();
        const bool possible = completion_exists(f.env);
        const auto result = ariadne::remain::estimate(f.env);
        require(!possible || !result.insufficient,
                "Provable shortage rejected an independently enumerated valid completion");
        feasible += possible; rejected += result.insufficient; ++checked;
    }
    require(checked == 2880 && feasible > 0 && rejected > 0, "Incomplete oracle coverage");
    std::cout << "oracle cases=" << checked << " feasible=" << feasible << " rejected=" << rejected << '\n';
}
} // namespace

int main() {
    try {
        joint_shortage_and_switch(); exact_fit_and_score(); real_commit_rejection_and_rollback(); fanout_sharing();
        shared_compute_receives_and_sends(); aliases_are_optimistic_bypasses();
        consumers_share_one_producer(); endpoints_share_gate(); directed_entry_and_exit();
        arbitrary_pe_count_and_order(); copy_readonly_and_bounds(); exhaustive_small_completions();
        std::cout << "remainestimate proof bounds, sharing, score, isolation and exhaustive completion: PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "remainestimate: FAIL: " << error.what() << '\n';
        return 1;
    }
}
