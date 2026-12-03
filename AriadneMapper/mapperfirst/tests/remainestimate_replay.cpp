#include "frontier_guard.h"
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
void report(const char* name, int decision, const Env& state) {
    const auto r = ariadne::frontier::check(state);
    std::cout << "[remain-replay] " << name << " decision=" << decision
              << " reason=" << ariadne::frontier::reason_name(r.reason)
              << " gate=";
    for (int pe : r.remainder.gate) std::cout << pe << ',';
    std::cout << " capacity=" << r.remainder.capacity << " demand_lb=" << r.remainder.demand
              << " slack=" << r.remainder.slack << " risk=" << r.remainder.risk << '\n';
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 3, "Usage: remainestimate_replay input.dot recorded-prefix.txt");
        std::ifstream input(argv[2]);
        int count, steps, forwarding, peak;
        require(bool(input >> count >> steps >> forwarding >> peak), "Invalid prefix header");
        std::vector<std::vector<int>> placements(count, std::vector<int>(2));
        for (auto& pair : placements) require(bool(input >> pair[0] >> pair[1]), "Invalid placement");
        std::vector<int> routed(steps);
        for (int i = 0; i < steps; ++i) {
            int index;
            require(bool(input >> index >> routed[i]) && index == i, "Invalid route mode");
        }
        Env env(argv[1], 144, 0, 0, 8, 1, true, RouteCostMode::Smooth);
        env.child_lookahead = env.commit_fallback = env.frontier_guard = env.autoB = true;
        require(count == env.num_nodes && steps == 170, "Wrong known NW fixture");
        int first_shortage = -1;
        for (int i = 0; i < steps; ++i) {
            const int action = placements[env.opnodes_list[i]->op_num][1];
            if (routed[i]) env.test_step_mul(action, 0);
            else env.test_stepNew(action, 0, 1);
            require(env.routing_penalty >= 0 && env.maxInst < 8, "Original replay failed");
            if (i == 168) {
                std::unique_ptr<Env> alternate(env.envCopy());
                alternate->remainestimate = true;
                alternate->test_step_mul(132, 0);
                report("alternate169", i + 1, *alternate);
                require(alternate->routing_penalty >= 0, "Alternative169 routing failed");
                alternate->remainestimate = false;
                require(ariadne::frontier::check(*alternate).status == ariadne::frontier::Status::Pass,
                        "Legacy checker no longer accepts original two-step alternative");
                alternate->remainestimate = true;
                require(ariadne::frontier::check(*alternate).reason == ariadne::frontier::Reason::BottleneckCapacity,
                        "Other independent future values were omitted from the alternative");
                alternate->test_step_mul(120, 0);
                report("alternate170", i + 2, *alternate);
                require(alternate->routing_penalty >= 0 &&
                        ariadne::frontier::check(*alternate).reason == ariadne::frontier::Reason::BottleneckCapacity,
                        "Alternative must route successfully but still expose the other joint demands");
            }
            env.remainestimate = true;
            const auto estimated = ariadne::frontier::check(env);
            if (estimated.reason == ariadne::frontier::Reason::BottleneckCapacity && first_shortage < 0) {
                first_shortage = i;
                report("first-original-shortage", i, env);
            }
            env.remainestimate = false;
        }
        require(env.op_mapping_list == placements && int(env.current_routepe.size()) == forwarding &&
                env.maxInst == peak, "Replay did not exactly match original state");
        require(ariadne::frontier::check(env).status == ariadne::frontier::Status::Pass,
                "Legacy guard should pass original prefix");
        env.remainestimate = true;
        report("original169", steps - 1, env);
        require(ariadne::frontier::check(env).reason == ariadne::frontier::Reason::BottleneckCapacity,
                "Known NW bottleneck was not detected before decision170");
        require(first_shortage == 162, "Expected earlier detection at the full PE130 commit");
        std::cout << "[remain-replay] EXACT_MATCH first_shortage=" << first_shortage
                  << " original_steps=" << steps << " forwarding=" << forwarding << " PASS\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[remain-replay] FAIL " << error.what() << '\n';
        return 1;
    }
}
