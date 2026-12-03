#include "montecarlo.h"
#include <iostream>
#include <stdexcept>

namespace {
void require(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

struct Graph {
    std::vector<int> tasks, ops, src, dst, levels, inners, depths;
    std::vector<std::vector<int>> parallel;
    explicit Graph(Utils& utils) {
        for (int node = 0; node < 10; ++node) {
            tasks.push_back(utils.dic_task_ch.at("add"));
            ops.push_back(node);
            levels.push_back(2);
            inners.push_back(3);
            depths.push_back(4);
            parallel.push_back({1, 2});
            if (node) { src.push_back(0); dst.push_back(node); }
        }
    }
    void reduce(Utils& utils, int max, bool with_metadata) {
        if (with_metadata)
            utils.reduceFanOut(tasks, ops, src, dst, levels, inners, depths, parallel, max);
        else
            utils.reduceFanOut(tasks, ops, src, dst, max);
    }
};

void zero_preserves_graph_and_metadata(bool with_metadata) {
    Utils utils;
    Graph graph(utils), before(graph);
    graph.reduce(utils, 0, with_metadata);
    require(graph.tasks == before.tasks && graph.ops == before.ops &&
            graph.src == before.src && graph.dst == before.dst,
            "Zero must preserve every operation and original high-fanout edge");
    require(graph.levels == before.levels && graph.inners == before.inners &&
            graph.depths == before.depths && graph.parallel == before.parallel,
            "Zero must preserve all loop and parallel metadata");
}

void four_preserves_connectivity_and_bound(bool with_metadata) {
    Utils utils;
    Graph graph(utils);
    graph.reduce(utils, 4, with_metadata);
    require(graph.ops.size() == 12 && graph.tasks.size() == 12,
            "Fanout four must retain the original nodes and add two splitter nodes");
    for (int node = 0; node < 10; ++node)
        require(std::find(graph.ops.begin(), graph.ops.end(), node) != graph.ops.end(),
                "A positive bound must not remove an original operation");
    std::vector<int> fanout(12, 0), seen(12, 0), pending{0};
    for (int source : graph.src) ++fanout.at(source);
    require(*std::max_element(fanout.begin(), fanout.end()) <= 4,
            "The positive fanout bound must remain enforced");
    seen[0] = 1;
    for (size_t i = 0; i < pending.size(); ++i)
        for (size_t edge = 0; edge < graph.src.size(); ++edge)
            if (graph.src[edge] == pending[i] && !seen.at(graph.dst[edge])) {
                seen[graph.dst[edge]] = 1;
                pending.push_back(graph.dst[edge]);
            }
    for (int child = 1; child < 10; ++child)
        require(seen[child], "Fanout splitting must preserve dataflow to every original child");
    if (with_metadata) {
        require(graph.levels.size() == graph.ops.size() && graph.inners.size() == graph.ops.size() &&
                graph.depths.size() == graph.ops.size() && graph.parallel.size() == graph.ops.size(),
                "Splitter nodes must have aligned metadata");
        require(std::all_of(graph.levels.begin(), graph.levels.end(), [](int value) { return value == 2; }),
                "Splitter nodes must retain the source loop level");
    }
}
}

int main() {
    try {
        zero_preserves_graph_and_metadata(false);
        zero_preserves_graph_and_metadata(true);
        four_preserves_connectivity_and_bound(false);
        four_preserves_connectivity_and_bound(true);
        std::cout << "PASS 4 fanout zero/default regression checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
