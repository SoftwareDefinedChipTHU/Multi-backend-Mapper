#include "montecarlo.h"
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

std::string signature(const Env& env) {
    std::ostringstream out;
    for (int value : env.oriop) out << "o" << value << ',';
    for (int value : env.immop) out << "i" << value << ',';
    for (int value : env.finalop) out << "f" << value << ',';
    for (const TaskNode* node : env.opnodes_list) {
        out << node->op_num << ':' << node->node_type << ':' << node->level
            << ':' << node->inner << ':' << node->depth << ':' << node->clusterWeight;
        for (int value : node->canParallel) out << "p" << value << ',';
        for (const TaskNode* child : node->child_nodes) out << "c" << child->op_num << ',';
        for (const TaskNode* parent : node->parent_nodes) out << "a" << parent->op_num << ',';
        out << ';';
    }
    return out.str();
}

std::set<std::pair<int, int>> original_edges(const Env& env) {
    const std::set<int> originals(env.oriop.begin(), env.oriop.end());
    std::set<std::pair<int, int>> result;
    for (const TaskNode* source : env.opnodes_list) {
        const int id = env.immop.at(source->op_num);
        if (!originals.count(id)) continue;
        std::set<int> seen;
        std::vector<const TaskNode*> pending(source->child_nodes.begin(), source->child_nodes.end());
        for (std::size_t index = 0; index < pending.size(); ++index) {
            const TaskNode* target = pending[index];
            if (!seen.insert(target->op_num).second) continue;
            const int destination = env.immop.at(target->op_num);
            if (originals.count(destination)) result.insert({id, destination});
            else pending.insert(pending.end(), target->child_nodes.begin(), target->child_nodes.end());
        }
    }
    return result;
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Expected NW DOT fixture");
        for (int fanout : {0, 4}) {
            Env implicit(argv[1], 36, 0, fanout, 16, 1, true, RouteCostMode::Smooth);
            Env enabled(argv[1], 36, 0, fanout, 16, 1, true, RouteCostMode::Smooth, true);
            Env disabled(argv[1], 36, 0, fanout, 16, 1, true, RouteCostMode::Smooth, false);
            require(signature(implicit) == signature(enabled), "Default must exactly match explicit longcut=1");
            require(enabled.num_nodes > disabled.num_nodes, "Fixture must actually exercise long-edge cutting");
            require(disabled.oriop == enabled.oriop, "Longcut must preserve original operation identities");
            require(original_edges(disabled) == original_edges(enabled), "Original dependencies must survive either setting");
            if (fanout == 0) {
                require(disabled.num_nodes == 321 && enabled.num_nodes == 326, "NW max0 must have 321/326 nodes without/with cuts");
                require(disabled.immop == disabled.oriop, "No fanout/longcut must retain exactly the original nodes");
                require(original_edges(disabled).size() == 636, "NW max0 must retain all 636 unique original edges");
            } else {
                require(disabled.num_nodes > static_cast<int>(disabled.oriop.size()), "Turning off longcut must retain fanout splitting");
                for (const TaskNode* node : disabled.opnodes_list)
                    require(node->child_nodes.size() <= 4, "Fanout splitting must still enforce max4");
            }
            std::unique_ptr<Env> clone(disabled.envCopy());
            require(signature(*clone) == signature(disabled), "Cloning must retain the selected parsed graph");
        }
        std::cout << "PASS longcut default equivalence, dependency preservation, fanout independence and cloning\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
