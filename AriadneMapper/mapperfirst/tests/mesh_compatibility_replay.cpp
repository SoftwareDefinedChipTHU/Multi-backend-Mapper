// Link this same runner against the saved legacy core and the current core.
// Replay explicit actions to compare the serial path independently of RNG.
#include "montecarlo.h"
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    Env env(argv[1],36,0,4,16,1,true,RouteCostMode::Smooth);
    std::ifstream actions(argv[2]);
    std::vector<int> placements(env.num_nodes);
    for (int& pe : placements) if (!(actions >> pe)) return 3;
    for (int i = 0; i < env.num_nodes; ++i) {
        const int pe = placements[env.opnodes_list[i]->op_num];
        env.test_step_mul(pe,0);
        if (env.routing_penalty < 0) return 4;
    }
    if (!env.dumpMapping()) return 5;
    std::ofstream output(argv[3]);
    output << env.maxInst << ' ' << env.addedRoute.size() << '\n';
    for (const auto& rows : {env.pe_mapping_list,env.routingNodePair,env.routingPath,env.route_mapping_list,
                            env.current_routepair,env.resolvedPair}) {
        for (const auto& row : rows) { for (int value : row) output << value << ' '; output << '\n'; }
        output << "end\n";
    }
    for (const auto& aliases : env.alias) {
        output << aliases.first << ':'; for (int pe : aliases.second) output << ' ' << pe; output << '\n';
    }
    return output.good() ? 0 : 6;
}
