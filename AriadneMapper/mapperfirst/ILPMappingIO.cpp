#include "ILPMapping.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <limits>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

namespace ariadne {
namespace mapping {
namespace {

using Clock = std::chrono::steady_clock;

double secondsSince(Clock::time_point start) {
    return std::chrono::duration<double>(Clock::now() - start).count();
}

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

std::string unquote(std::string text) {
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"')
        return text.substr(1, text.size() - 2);
    return text;
}

std::string attribute(const std::string& text, const std::string& key) {
    const std::regex pattern("\\b" + key + "\\s*=\\s*(\"[^\"]*\"|[^\\]\\s,;]+)");
    std::smatch match;
    return std::regex_search(text, match, pattern) ? unquote(match[1]) : "";
}

int integerAttribute(const std::string& text, const std::string& key) {
    const std::string value = attribute(text, key);
    if (value.empty()) return 0;
    std::size_t used = 0;
    int result = std::stoi(value, &used);
    require(used == value.size(), "Invalid integer attribute: " + key);
    return result;
}

void checkProblem(const Graph& graph, const Topology& topology, const Options& options) {
    const std::size_t pes = topology.links.size();
    require(pes > 0 && pes <= static_cast<std::size_t>(std::numeric_limits<int>::max()),
            "Topology must contain at least one PE");
    require(topology.ls_pe.size() == pes, "LS mask size differs from PE count");
    for (const auto& row : topology.links)
        require(row.size() == pes, "Topology matrix must be square");
    require(options.upper >= 0, "upper must be nonnegative");
    require(options.max_route >= 1, "max-route must be at least 1");
    if (options.router)
        require(options.router_slots > 1 && (options.router_slots & (options.router_slots - 1)) == 0,
                "router-slots must be a power of two greater than one");
    require(std::isfinite(options.time_limit_seconds) && options.time_limit_seconds >= 0,
            "time-limit must be finite and nonnegative (0 means unlimited)");
    require(graph.nodes.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()),
            "Too many DFG nodes");
    for (const Edge& edge : graph.edges) {
        require(edge.source >= 0 && edge.target >= 0 &&
                static_cast<std::size_t>(edge.source) < graph.nodes.size() &&
                static_cast<std::size_t>(edge.target) < graph.nodes.size(),
                "DFG edge references an invalid node index");
    }
}

// Keep the old fanout chain layout, with route nodes immediately after their
// original source. Use indices rather than original DOT IDs for metadata.
void splitFanout(Graph& graph, int maximum) {
    if (!maximum) return;
    require(maximum >= 2, "max-fanout must be 0 or at least 2");
    const int original_count = static_cast<int>(graph.nodes.size());
    int next_id = -1;
    for (const Node& node : graph.nodes) next_id = std::max(next_id, node.original_id);
    std::vector<int> order;
    for (int source = 0; source < original_count; ++source) {
        order.push_back(source);
        std::vector<std::size_t> outgoing;
        bool outside_loop = false;
        for (std::size_t e = 0; e < graph.edges.size(); ++e) {
            if (graph.edges[e].source == source) {
                outgoing.push_back(e);
                if (graph.nodes[source].opcode == "loopout" &&
                    graph.nodes[graph.edges[e].target].level != graph.nodes[source].level)
                    outside_loop = true;
            }
        }
        if (outgoing.size() <= static_cast<std::size_t>(maximum)) continue;
        std::size_t cursor = static_cast<std::size_t>(maximum - 1);
        int previous = source;
        while (cursor < outgoing.size()) {
            require(next_id < std::numeric_limits<int>::max(), "DOT node ID overflow");
            Node route = graph.nodes[source];
            route.original_id = ++next_id;
            route.name = "route" + std::to_string(next_id);
            route.opcode = "route";
            route.generated = true;
            if (outside_loop) {
                route.level = route.inner = route.depth = 0;
                route.can_parallel.clear();
            }
            const int added = static_cast<int>(graph.nodes.size());
            graph.nodes.push_back(route);
            order.push_back(added);
            const std::size_t remaining = outgoing.size() - cursor;
            const std::size_t take = remaining > static_cast<std::size_t>(maximum)
                ? static_cast<std::size_t>(maximum - 1) : remaining;
            for (std::size_t k = 0; k < take; ++k)
                graph.edges[outgoing[cursor + k]].source = added;
            graph.edges.push_back(Edge{previous, added, 0});
            previous = added;
            cursor += take;
        }
    }
    std::vector<int> indices(graph.nodes.size());
    std::vector<Node> reordered;
    for (std::size_t i = 0; i < order.size(); ++i) {
        indices[order[i]] = static_cast<int>(i);
        reordered.push_back(graph.nodes[order[i]]);
    }
    graph.nodes.swap(reordered);
    for (Edge& edge : graph.edges) {
        edge.source = indices[edge.source];
        edge.target = indices[edge.target];
    }
}

std::vector<std::vector<int>> candidatePaths(const Topology& topology, int max_route) {
    const int pes = static_cast<int>(topology.links.size());
    std::vector<std::vector<int>> paths;
    std::vector<std::vector<int>> neighbors(pes);
    for (int p = 0; p < pes; ++p) {
        for (int q = 0; q < pes; ++q) {
            if (topology.links[p][q] == 1) {
                paths.push_back({p, q});
                if (p != q) neighbors[p].push_back(q);
            }
        }
    }
    // Multihop alternatives to an available direct link consume extra PE
    // resources and cannot improve feasibility in this model. Keep the old
    // candidate policy: direct links, then bounded simple non-direct paths.
    const int maximum = std::min(max_route, pes - 1);
    for (int start = 0; start < pes && maximum >= 2; ++start) {
        std::vector<int> path{start};
        std::vector<unsigned char> visited(pes, 0);
        visited[start] = 1;
        std::function<void(int)> visit = [&](int current) {
            if (path.size() - 1 >= static_cast<std::size_t>(maximum)) return;
            for (int next : neighbors[current]) {
                if (visited[next]) continue;
                visited[next] = 1;
                path.push_back(next);
                if (path.size() > 2 && topology.links[start][next] != 1) {
                    require(paths.size() < 1000000,
                            "More than 1,000,000 candidate paths; reduce max-route");
                    paths.push_back(path);
                }
                visit(next);
                path.pop_back();
                visited[next] = 0;
            }
        };
        visit(start);
    }
    return paths;
}


void writeList(std::ostream& output, const std::vector<int>& values, const char* separator) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) output << separator;
        output << values[i];
    }
}

} // namespace

bool Node::isMemory() const {
    return opcode == "loadi" || opcode == "storei" || opcode == "load" || opcode == "store";
}

const char* statusName(Status status) {
    if (status == Status::sat) return "SATISFIABLE";
    if (status == Status::unsat) return "UNSATISFIABLE";
    return "UNKNOWN";
}


Graph readDot(std::istream& input, int max_fanout) {
    require(max_fanout == 0 || max_fanout >= 2, "max-fanout must be 0 or at least 2");
    const std::string identifier = "(\"[^\"]+\"|[A-Za-z_][A-Za-z_0-9]*)";
    const std::regex node_pattern("^\\s*" + identifier + "\\s*\\[");
    const std::regex edge_pattern("^\\s*" + identifier + "\\s*->\\s*" + identifier);
    const std::regex trailing_id("([0-9]+)$");
    const std::regex parallel_pattern("\\bcanParallel\\s*=\\s*([^\\]]+)");
    std::vector<Node> raw_nodes;
    struct RawEdge { std::string source, target; int operand; };
    std::vector<RawEdge> raw_edges;
    std::map<std::string, int> raw_index;
    std::set<int> ids;
    std::string line;
    int line_number = 0;
    while (std::getline(input, line)) {
        ++line_number;
        const std::size_t first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos || line.compare(first, 2, "//") == 0 || line[first] == '#')
            continue;
        std::smatch match;
        if (std::regex_search(line, match, edge_pattern)) {
            raw_edges.push_back({unquote(match[1]), unquote(match[2]), integerAttribute(line, "operand")});
        } else if (std::regex_search(line, match, node_pattern) && !attribute(line, "opcode").empty()) {
            Node node;
            node.name = unquote(match[1]);
            node.opcode = attribute(line, "opcode");
            node.level = integerAttribute(line, "level");
            node.inner = integerAttribute(line, "inner");
            node.depth = integerAttribute(line, "depth");
            std::smatch number;
            require(std::regex_search(node.name, number, trailing_id),
                    "DOT node must end in a numeric ID: " + node.name);
            node.original_id = std::stoi(number[1]);
            require(ids.insert(node.original_id).second, "Duplicate DOT numeric ID: " + node.name);
            require(raw_index.emplace(node.name, static_cast<int>(raw_nodes.size())).second,
                    "Duplicate DOT node: " + node.name);
            if (std::regex_search(line, number, parallel_pattern)) {
                std::string values = unquote(number[1]);
                if (values.find("null") == std::string::npos) {
                    std::replace(values.begin(), values.end(), ',', ' ');
                    std::istringstream list(values);
                    int value;
                    while (list >> value) node.can_parallel.push_back(value);
                    require(list.eof(), "Invalid canParallel list: " + node.name);
                }
            }
            raw_nodes.push_back(node);
        } else {
            require(line.find("->") == std::string::npos && line.find("opcode") == std::string::npos,
                    "Unsupported DOT declaration at line " + std::to_string(line_number));
        }
    }
    require(!input.bad(), "Failed reading DOT input");
    require(!raw_nodes.empty(), "DOT input contains no operation declarations");
    Graph graph;
    std::vector<int> remap(raw_nodes.size(), -1);
    for (std::size_t i = 0; i < raw_nodes.size(); ++i) {
        if (raw_nodes[i].opcode != "const") {
            remap[i] = static_cast<int>(graph.nodes.size());
            graph.nodes.push_back(raw_nodes[i]);
            graph.original_ops.push_back(raw_nodes[i].original_id);
        }
    }
    for (const RawEdge& edge : raw_edges) {
        auto source = raw_index.find(edge.source), target = raw_index.find(edge.target);
        require(source != raw_index.end() && target != raw_index.end(),
                "Undeclared DOT endpoint: " + edge.source + " -> " + edge.target);
        if (remap[source->second] < 0) continue;
        require(remap[target->second] >= 0, "Non-constant edge targets a constant: " + edge.target);
        graph.edges.push_back({remap[source->second], remap[target->second], edge.operand});
    }
    splitFanout(graph, max_fanout);
    return graph;
}

Graph readDotFile(const std::string& path, int max_fanout) {
    std::ifstream input(path);
    require(input.is_open(), "Cannot open DOT: " + path);
    return readDot(input, max_fanout);
}

Topology makeDefaultTopology(int pe_count, int ls_count) {
    require(pe_count > 0, "PE count must be positive");
    const int width = static_cast<int>(std::sqrt(pe_count));
    require(width * width == pe_count, "Default topology requires a square PE count");
    require(ls_count >= 0 && ls_count <= pe_count, "Invalid LS PE count");
    Topology topology;
    topology.links.assign(pe_count, std::vector<int>(pe_count, 0));
    topology.ls_pe.assign(pe_count, 0);
    for (int p = 0; p < pe_count; ++p) {
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                const int row = (p / width + dr + width) % width;
                const int column = (p % width + dc + width) % width;
                topology.links[p][row * width + column] = 1;
            }
        }
        topology.ls_pe[p] = p >= pe_count - ls_count;
    }
    return topology;
}

Topology makeRouterTopology(int pe_count, int ls_count, int kind) {
    require(kind == 1 || kind == 2, "router-like must be 1 (eight neighbours) or 2 (four neighbours)");
    auto topology = makeDefaultTopology(pe_count, ls_count);
    if (kind == 2) {
        const int width = static_cast<int>(std::sqrt(pe_count));
        for (int p = 0; p < pe_count; ++p) {
            std::fill(topology.links[p].begin(), topology.links[p].end(), 0);
            topology.links[p][p] = 1;
            for (const auto& offset : std::vector<std::pair<int, int>>{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
                const int row = (p / width + offset.first + width) % width;
                const int column = (p % width + offset.second + width) % width;
                topology.links[p][row * width + column] = 1;
            }
        }
    }
    return topology;
}

Topology readTopologyFile(const std::string& path, int ls_count) {
    std::ifstream input(path);
    require(input.is_open(), "Cannot open topology: " + path);
    Topology topology;
    std::string line;
    while (std::getline(input, line)) {
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.resize(comment);
        if (line.find("CGRA shape is") != std::string::npos) continue;
        for (char& c : line) if (c == '[' || c == ']' || c == ',') c = ' ';
        std::istringstream values(line);
        std::vector<int> row;
        int value;
        while (values >> value) row.push_back(value);
        require(values.eof(), "Invalid topology matrix row");
        if (!row.empty()) topology.links.push_back(row);
    }
    require(!input.bad(), "Failed reading topology");
    const int pes = static_cast<int>(topology.links.size());
    require(pes > 0, "Topology contains no matrix rows");
    for (const auto& row : topology.links)
        require(row.size() == topology.links.size(), "Topology matrix must be square");
    if (ls_count < 0) ls_count = pes;
    require(ls_count <= pes, "Invalid LS PE count");
    topology.ls_pe.resize(pes);
    for (int p = 0; p < pes; ++p) topology.ls_pe[p] = p >= pes - ls_count;
    return topology;
}


void validateMapping(const Graph& graph, const Topology& topology,
                     const Options& options, const MappingResult& result) {
    checkProblem(graph, topology, options);
    require(result.status == Status::sat, "Only SAT results have a mapping");
    const std::size_t nodes = graph.nodes.size(), pes = topology.links.size();
    require(result.placement.size() == nodes && result.forwarding.size() == nodes &&
            result.paths.size() == graph.edges.size(), "Incorrect mapping dimensions");
    std::vector<int> operations(pes, 0), resources(pes, 0);
    std::vector<std::vector<unsigned char>> used(nodes, std::vector<unsigned char>(pes, 0));
    for (std::size_t u = 0; u < nodes; ++u) {
        const int p = result.placement[u];
        require(p >= 0 && static_cast<std::size_t>(p) < pes, "Missing or invalid node placement");
        require(result.forwarding[u].size() == pes, "Incorrect forwarding dimensions");
        require(!graph.nodes[u].isMemory() || topology.ls_pe[p], "Memory node placed on a non-LS PE");
        ++operations[p];
        ++resources[p];
    }
    if (options.router) {
        require(result.router && result.router_forwarding.size() == nodes && result.router_load.size() == pes,
                "Incorrect router result dimensions");
        std::vector<std::map<int, int>> parents(nodes);
        std::vector<int> router_load(pes, 0);
        for (std::size_t e = 0; e < graph.edges.size(); ++e) {
            const auto& edge = graph.edges[e];
            const auto& path = result.paths[e];
            const int source = result.placement[edge.source], target = result.placement[edge.target];
            if (topology.links[source][target] == 1) {
                require(path == std::vector<int>({source, target}), "Fixed PE delivery must use its direct link");
                continue;
            }
            require(path.size() >= 3 && path.size() - 3 <= static_cast<std::size_t>(options.max_route),
                    "Router route exceeds max-route");
            require(path.front() == source && path[1] == source + static_cast<int>(pes) &&
                    path.back() == target && path[path.size() - 2] == target + static_cast<int>(pes),
                    "Router injection/ejection differs from placement");
            std::set<int> visited;
            for (std::size_t k = 1; k + 1 < path.size(); ++k) {
                const int router = path[k] - static_cast<int>(pes);
                require(router >= 0 && static_cast<std::size_t>(router) < pes, "Mixed PE/router route");
                require(visited.insert(router).second, "Router route contains a cycle");
                const int parent = k == 1 ? -1 : path[k - 1] - static_cast<int>(pes);
                if (parent >= 0) require(topology.links[parent][router] == 1, "Nonexistent directed router link");
                const auto inserted = parents[edge.source].emplace(router, parent);
                require(inserted.second || inserted.first->second == parent, "Source router has two parents");
                used[edge.source][router] = 1;
            }
        }
        for (std::size_t u = 0; u < nodes; ++u) {
            require(result.router_forwarding[u].size() == pes, "Incorrect router tag dimensions");
            for (std::size_t p = 0; p < pes; ++p) {
                require(result.forwarding[u][p] == 0, "Router forwarding consumes a PE instruction");
                require(result.router_forwarding[u][p] == used[u][p], "Router tags differ from serialized paths");
                router_load[p] += used[u][p];
            }
        }
        for (int occupied : operations) require(occupied <= options.upper, "PE operation capacity exceeded");
        for (int occupied : router_load) require(occupied <= options.router_slots, "Router table capacity exceeded");
        require(result.operation_load == operations && result.resource_load == operations,
                "Recorded PE occupancy differs from operations");
        require(result.router_load == router_load, "Recorded router occupancy differs from source tags");
        return;
    }
    for (std::size_t e = 0; e < graph.edges.size(); ++e) {
        const Edge& edge = graph.edges[e];
        const auto& path = result.paths[e];
        require(path.size() >= 2 && path.size() - 1 <= static_cast<std::size_t>(options.max_route),
                "Missing route or route exceeds max-route");
        require(path.front() == result.placement[edge.source] &&
                path.back() == result.placement[edge.target], "Route endpoints disagree with placement");
        std::set<int> visited;
        for (std::size_t k = 0; k < path.size(); ++k) {
            require(path[k] >= 0 && static_cast<std::size_t>(path[k]) < pes, "Invalid route PE");
            if (!(path.size() == 2 && path.front() == path.back()))
                require(visited.insert(path[k]).second, "Route revisits a PE");
            if (k) require(topology.links[path[k - 1]][path[k]] == 1, "Route uses a nonexistent directed link");
            if (k && k + 1 < path.size()) used[edge.source][path[k]] = 1;
        }
    }
    for (std::size_t u = 0; u < nodes; ++u) {
        for (std::size_t p = 0; p < pes; ++p) {
            require(result.forwarding[u][p] == used[u][p], "Forwarding differs from selected paths");
            resources[p] += used[u][p];
        }
    }
    for (int occupied : resources) require(occupied <= options.upper, "PE resource capacity exceeded");
    require(result.operation_load == operations && result.resource_load == resources,
            "Recorded PE occupancy differs from independent resource count");
}

void writeMapping(const std::string& path, const Graph& graph, const MappingResult& result) {
    std::ofstream output(path);
    require(output.is_open(), "Cannot write mapping: " + path);
    if (result.status != Status::sat) {
        output << "ILP status: " << statusName(result.status) << "\nNo mapping produced.\n";
    } else {
        output << "Dumping mapping results!\nplacement results!\n[";
        for (std::size_t u = 0; u < graph.nodes.size(); ++u)
            output << (u ? "\n" : "") << "[ 0 " << result.placement[u] << ']';
        output << "]\noriginal ops!\n[ ";
        writeList(output, graph.original_ops, " ");
        output << "]\nfanout reduced ops!\n[ ";
        for (std::size_t u = 0; u < graph.nodes.size(); ++u) {
            if (u) output << ' ';
            output << graph.nodes[u].original_id;
        }
        output << "]\nfinal processing ops!\n[ ";
        for (std::size_t u = 0; u < graph.nodes.size(); ++u) output << (u ? " " : "") << u;
        output << "]\nconnections!\n[";
        for (std::size_t e = 0; e < graph.edges.size(); ++e) {
            if (e) output << ", ";
            output << '[' << graph.edges[e].source << ", " << graph.edges[e].target << ']';
        }
        output << "]\nconnection paths!\n[";
        for (std::size_t e = 0; e < result.paths.size(); ++e) {
            if (e) output << ", ";
            output << '[';
            writeList(output, result.paths[e], ", ");
            output << ']';
        }
        output << "]\nmapping dumped over!\nILP status: SATISFIABLE\n";
        // CodeEmitMerge's legacy path parser is greedy through the last ']'.
        // Router maps must end their bracketed data at connection paths;
        // resource statistics remain available in the JSON output.
        if (!result.router) {
            output << "PE operation counts: [";
            writeList(output, result.operation_load, ", ");
            output << "]\nPE operation+forwarding counts: [";
            writeList(output, result.resource_load, ", ");
            output << "]\n";
        }
    }
    require(static_cast<bool>(output), "Failed writing mapping: " + path);
}

} // namespace mapping
} // namespace ariadne
