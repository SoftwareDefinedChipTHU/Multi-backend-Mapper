#include "SATMapper.h"
#ifndef ARIADNE_MAPPING_IO_ONLY
#include "SATModel.h"
#include "cadical.hpp"
#endif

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
namespace sat {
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

#ifndef ARIADNE_MAPPING_IO_ONLY
class Deadline : public CaDiCaL::Terminator {
public:
    explicit Deadline(double seconds) : start_(Clock::now()), seconds_(seconds) {}
    bool terminate() override { return seconds_ > 0 && secondsSince(start_) >= seconds_; }
private:
    Clock::time_point start_;
    double seconds_;
};
#endif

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

#ifndef ARIADNE_MAPPING_IO_ONLY
CNFEncoder::CNFEncoder(CaDiCaL::Solver& solver, bool record)
    : solver_(solver), record_(record) {}

int CNFEncoder::newVariable() {
    const int variable = solver_.declare_one_more_variable();
    variables_ = std::max(variables_, variable);
    return variable;
}

void CNFEncoder::addClause(const std::vector<int>& literals) {
    for (int literal : literals) {
        require(literal != 0 && literal != std::numeric_limits<int>::min() &&
                std::abs(literal) <= variables_, "Invalid or undeclared CNF literal");
    }
    for (int literal : literals) solver_.add(literal);
    solver_.add(0); // The empty vector intentionally encodes false.
    ++clauses_;
    if (record_) recorded_.push_back(literals);
}

void CNFEncoder::atMost(const std::vector<int>& literals, int bound) {
    if (bound < 0) { addClause({}); return; }
    if (static_cast<std::size_t>(bound) >= literals.size()) return;
    if (!bound) {
        for (int literal : literals) addClause({-literal});
        return;
    }
    // Sinz sequential counter, with impossible prefix counts omitted.
    // s[i][j] is forced true when at least j+1 of a[0..i] are true.
    std::vector<std::vector<int>> s(literals.size() - 1);
    for (std::size_t i = 0; i + 1 < literals.size(); ++i) {
        s[i].resize(std::min(i + 1, static_cast<std::size_t>(bound)));
        for (int& variable : s[i]) variable = newVariable();
        addClause({-literals[i], s[i][0]});
        if (i) {
            for (std::size_t j = 0; j < s[i - 1].size(); ++j)
                addClause({-s[i - 1][j], s[i][j]});
            for (std::size_t j = 1; j < s[i].size(); ++j)
                addClause({-literals[i], -s[i - 1][j - 1], s[i][j]});
        }
    }
    for (std::size_t i = 1; i < literals.size(); ++i) {
        if (s[i - 1].size() == static_cast<std::size_t>(bound))
            addClause({-literals[i], -s[i - 1][bound - 1]});
    }
}

void CNFEncoder::exactlyOne(const std::vector<int>& literals) {
    addClause(literals);
    if (literals.size() <= 8) {
        for (std::size_t i = 0; i < literals.size(); ++i)
            for (std::size_t j = i + 1; j < literals.size(); ++j)
                addClause({-literals[i], -literals[j]});
    } else {
        atMost(literals, 1);
    }
}

void CNFEncoder::writeDimacs(const std::string& path) const {
    require(record_, "CNF recording was not enabled");
    std::ofstream output(path);
    require(output.is_open(), "Cannot write CNF: " + path);
    output << "p cnf " << variables_ << ' ' << clauses_ << '\n';
    for (const auto& clause : recorded_) {
        for (int literal : clause) output << literal << ' ';
        output << "0\n";
    }
    require(static_cast<bool>(output), "Failed writing CNF: " + path);
}
#endif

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

#ifndef ARIADNE_MAPPING_IO_ONLY
struct SATModel::Impl {
    const Graph& graph;
    const Topology& topology;
    Options options;
    int nodes, pes;
    CaDiCaL::Solver solver;
    CNFEncoder cnf;
    std::vector<std::vector<int>> x, z, y, route_indices, paths;
    std::vector<std::vector<std::vector<int>>> router_arcs, router_depth;
    std::vector<int> routing;
    MappingResult result;

    Impl(const Graph& graph, const Topology& topology, const Options& options)
        : graph(graph), topology(topology), options(options),
          nodes(static_cast<int>(graph.nodes.size())), pes(static_cast<int>(topology.links.size())),
          cnf(solver, !options.cnf_path.empty()) {
        checkProblem(graph, topology, options);
        const auto start = Clock::now();
        solver.set("quiet", options.verbose ? 0 : 1);
        if (options.router) {
            encodeRouter();
            result.router = true;
            result.variables = cnf.variables();
            result.clauses = cnf.clauses();
            result.encode_seconds = secondsSince(start);
            return;
        }
        x.assign(nodes, std::vector<int>(pes));
        z.assign(nodes, std::vector<int>(pes));
        std::vector<std::vector<int>> z_users(static_cast<std::size_t>(nodes) * pes);
        y.resize(graph.edges.size());
        route_indices.resize(graph.edges.size());
        paths = candidatePaths(topology, options.max_route);
        result.candidate_paths = paths.size();
        std::ofstream index;
        if (!options.cnf_path.empty()) {
            index.open(options.cnf_path + ".vars");
            require(index.is_open(), "Cannot write CNF variable index");
            index << "# id kind node_index/or_edge_index pe/or_path_index original_id_or_path\n";
        }
        for (int u = 0; u < nodes; ++u) {
            std::vector<int> allowed;
            for (int p = 0; p < pes; ++p) {
                x[u][p] = cnf.newVariable();
                z[u][p] = cnf.newVariable();
                if (index.is_open()) {
                    index << x[u][p] << " X " << u << ' ' << p << ' ' << graph.nodes[u].original_id << '\n';
                    index << z[u][p] << " Z " << u << ' ' << p << ' ' << graph.nodes[u].original_id << '\n';
                }
                if (!graph.nodes[u].isMemory() || topology.ls_pe[p]) allowed.push_back(x[u][p]);
                else cnf.addClause({-x[u][p]});
            }
            cnf.exactlyOne(allowed);
        }
        for (std::size_t e = 0; e < graph.edges.size(); ++e) {
            const Edge& edge = graph.edges[e];
            for (std::size_t r = 0; r < paths.size(); ++r) {
                const auto& path = paths[r];
                if (edge.source == edge.target && path.front() != path.back()) continue;
                if (graph.nodes[edge.source].isMemory() && !topology.ls_pe[path.front()]) continue;
                if (graph.nodes[edge.target].isMemory() && !topology.ls_pe[path.back()]) continue;
                const int selected = cnf.newVariable();
                y[e].push_back(selected);
                route_indices[e].push_back(static_cast<int>(r));
                cnf.addClause({-selected, x[edge.source][path.front()]});
                cnf.addClause({-selected, x[edge.target][path.back()]});
                for (std::size_t k = 1; k + 1 < path.size(); ++k) {
                    cnf.addClause({-selected, z[edge.source][path[k]]});
                    z_users[static_cast<std::size_t>(edge.source) * pes + path[k]].push_back(selected);
                }
                if (index.is_open()) {
                    index << selected << " Y " << e << ' ' << r << " [";
                    writeList(index, path, ",");
                    index << "]\n";
                }
            }
            cnf.exactlyOne(y[e]);
        }
        for (int p = 0; p < pes; ++p) {
            std::vector<int> resources;
            for (int u = 0; u < nodes; ++u) {
                if (!graph.nodes[u].isMemory() || topology.ls_pe[p]) resources.push_back(x[u][p]);
                const auto& users = z_users[static_cast<std::size_t>(u) * pes + p];
                std::vector<int> clause{-z[u][p]};
                clause.insert(clause.end(), users.begin(), users.end());
                cnf.addClause(clause); // Z iff a selected route forwards this source here.
                if (!users.empty()) {
                    resources.push_back(z[u][p]);
                    routing.push_back(z[u][p]);
                }
            }
            cnf.atMost(resources, options.upper);
        }
        // Necessary capacity bounds also catch oversized graphs without search.
        if (static_cast<std::uint64_t>(nodes) > static_cast<std::uint64_t>(pes) * options.upper)
            cnf.addClause({});
        const auto memory_nodes = std::count_if(graph.nodes.begin(), graph.nodes.end(),
                                              [](const Node& node) { return node.isMemory(); });
        const auto memory_pes = std::count_if(topology.ls_pe.begin(), topology.ls_pe.end(),
                                            [](int value) { return value != 0; });
        if (static_cast<std::uint64_t>(memory_nodes) >
            static_cast<std::uint64_t>(memory_pes) * options.upper) cnf.addClause({});
        if (!options.cnf_path.empty()) cnf.writeDimacs(options.cnf_path);
        if (index.is_open()) {
            index << "# Unlisted variable IDs are cardinality auxiliaries.\n";
            require(static_cast<bool>(index), "Failed writing CNF variable index");
            index.close();
        }
        result.variables = cnf.variables();
        result.clauses = cnf.clauses();
        result.encode_seconds = secondsSince(start);

    }

    void encodeRouter() {
        // X places operations; Z counts a source tag once per router. Router
        // arcs select one parent, and strictly increasing depths forbid cycles
        // and bound the entire source tree by max_route router links.
        const int hops = std::min(options.max_route, pes - 1);
        x.assign(nodes, std::vector<int>(pes));
        z.assign(nodes, std::vector<int>(pes));
        router_arcs.assign(nodes, std::vector<std::vector<int>>(pes, std::vector<int>(pes)));
        router_depth.assign(nodes, std::vector<std::vector<int>>(pes, std::vector<int>(hops + 1)));
        std::ofstream index;
        if (!options.cnf_path.empty()) {
            index.open(options.cnf_path + ".vars");
            require(index.is_open(), "Cannot write CNF variable index");
            index << "# id kind source_node router_or_PE details\n";
        }
        for (int u = 0; u < nodes; ++u) {
            std::vector<int> allowed;
            for (int p = 0; p < pes; ++p) {
                x[u][p] = cnf.newVariable();
                z[u][p] = cnf.newVariable();
                if (index.is_open()) {
                    index << x[u][p] << " X " << u << ' ' << p << ' ' << graph.nodes[u].original_id << '\n';
                    index << z[u][p] << " R " << u << ' ' << p << ' ' << graph.nodes[u].original_id << '\n';
                }
                if (!graph.nodes[u].isMemory() || topology.ls_pe[p]) allowed.push_back(x[u][p]);
                else cnf.addClause({-x[u][p]});
            }
            cnf.exactlyOne(allowed);
        }
        std::vector<std::vector<int>> deliveries(static_cast<std::size_t>(nodes) * pes);
        for (std::size_t e = 0; e < graph.edges.size(); ++e) {
            const auto& edge = graph.edges[e];
            for (int q = 0; q < pes; ++q) {
                const int delivery = cnf.newVariable();
                cnf.addClause({-delivery, x[edge.target][q]});
                cnf.addClause({-delivery, z[edge.source][q]});
                std::vector<int> needed{-x[edge.target][q], delivery};
                for (int p = 0; p < pes; ++p) if (topology.links[p][q] == 1) {
                    cnf.addClause({-delivery, -x[edge.source][p]});
                    needed.push_back(x[edge.source][p]);
                }
                cnf.addClause(needed); // Router delivery iff a fixed PE link is unavailable.
                deliveries[static_cast<std::size_t>(edge.source) * pes + q].push_back(delivery);
                if (index.is_open()) index << delivery << " B " << e << ' ' << q << '\n';
            }
        }
        for (int u = 0; u < nodes; ++u) {
            for (int p = 0; p < pes; ++p) {
                auto& depths = router_depth[u][p];
                std::vector<int> occupied{-z[u][p]};
                for (int k = 0; k <= hops; ++k) {
                    depths[k] = cnf.newVariable();
                    cnf.addClause({-depths[k], z[u][p]});
                    occupied.push_back(depths[k]);
                    if (index.is_open()) index << depths[k] << " D " << u << ' ' << p << ' ' << k << '\n';
                }
                cnf.addClause(occupied);
                cnf.atMost(depths, 1);
                cnf.addClause({-depths[0], x[u][p]});
                cnf.addClause({-z[u][p], -x[u][p], depths[0]});
            }
            for (int p = 0; p < pes; ++p) for (int q = 0; q < pes; ++q) {
                if (p == q || topology.links[p][q] != 1) continue;
                const int arc = router_arcs[u][p][q] = cnf.newVariable();
                cnf.addClause({-arc, z[u][p]});
                cnf.addClause({-arc, z[u][q]});
                cnf.addClause({-arc, -x[u][q]}); // Injection root never has a router parent.
                for (int k = 0; k < hops; ++k)
                    cnf.addClause({-arc, -router_depth[u][p][k], router_depth[u][q][k + 1]});
                cnf.addClause({-arc, -router_depth[u][p][hops]});
                if (index.is_open()) index << arc << " A " << u << ' ' << p << ' ' << q << '\n';
            }
            for (int p = 0; p < pes; ++p) {
                std::vector<int> incoming, connected{-z[u][p], x[u][p]}, useful{-z[u][p]};
                for (int q = 0; q < pes; ++q) {
                    if (router_arcs[u][q][p]) {
                        incoming.push_back(router_arcs[u][q][p]);
                        connected.push_back(router_arcs[u][q][p]);
                    }
                    if (router_arcs[u][p][q]) useful.push_back(router_arcs[u][p][q]);
                }
                const auto& targets = deliveries[static_cast<std::size_t>(u) * pes + p];
                useful.insert(useful.end(), targets.begin(), targets.end());
                cnf.addClause(connected);
                cnf.atMost(incoming, 1);
                cnf.addClause(useful); // Every leaf delivers; there are no unused tree branches.
            }
        }
        for (int p = 0; p < pes; ++p) {
            std::vector<int> operations, tags;
            for (int u = 0; u < nodes; ++u) {
                operations.push_back(x[u][p]);
                tags.push_back(z[u][p]);
                routing.push_back(z[u][p]);
            }
            cnf.atMost(operations, options.upper);
            cnf.atMost(tags, options.router_slots);
        }
        if (static_cast<std::uint64_t>(nodes) > static_cast<std::uint64_t>(pes) * options.upper)
            cnf.addClause({});
        const auto memory_nodes = std::count_if(graph.nodes.begin(), graph.nodes.end(),
                                              [](const Node& node) { return node.isMemory(); });
        const auto memory_pes = std::count_if(topology.ls_pe.begin(), topology.ls_pe.end(),
                                            [](int value) { return value != 0; });
        if (static_cast<std::uint64_t>(memory_nodes) > static_cast<std::uint64_t>(memory_pes) * options.upper)
            cnf.addClause({});
        if (!options.cnf_path.empty()) cnf.writeDimacs(options.cnf_path);
        if (index.is_open()) require(static_cast<bool>(index), "Failed writing router CNF variable index");
    }

    MappingResult decode(int status) {
        MappingResult result = this->result;
        result.variables = cnf.variables();
        result.clauses = cnf.clauses();
        result.status = status == 10 ? Status::sat : status == 20 ? Status::unsat : Status::unknown;
        if (result.status != Status::sat) return result;
        result.placement.assign(nodes, -1);
        result.paths.resize(graph.edges.size());
        result.selected_path_indices.assign(graph.edges.size(), -1);
        result.forwarding.assign(nodes, std::vector<unsigned char>(pes, 0));
        if (options.router) {
            result.router_forwarding.assign(nodes, std::vector<unsigned char>(pes, 0));
            result.router_load.assign(pes, 0);
        }
        result.operation_load.assign(pes, 0);
        result.resource_load.assign(pes, 0);
        for (int u = 0; u < nodes; ++u) {
            for (int p = 0; p < pes; ++p) {
                const bool placed = solver.val(x[u][p]) > 0;
                const bool forwarded = solver.val(z[u][p]) > 0;
                if (placed) {
                    require(result.placement[u] == -1, "SAT model places a node twice");
                    result.placement[u] = p;
                    ++result.operation_load[p];
                    ++result.resource_load[p];
                }
                if (options.router) {
                    result.router_forwarding[u][p] = forwarded;
                    if (forwarded) ++result.router_load[p];
                } else {
                    result.forwarding[u][p] = forwarded;
                    if (forwarded) ++result.resource_load[p];
                }
            }
        }
        if (options.router) {
            for (std::size_t e = 0; e < graph.edges.size(); ++e) {
                const auto& edge = graph.edges[e];
                const int source = result.placement[edge.source], target = result.placement[edge.target];
                if (topology.links[source][target] == 1) {
                    result.paths[e] = {source, target};
                    continue;
                }
                std::vector<int> branch;
                std::set<int> seen;
                int cursor = target;
                while (true) {
                    require(seen.insert(cursor).second, "Router model contains a parent cycle");
                    branch.push_back(cursor + pes);
                    if (cursor == source) break;
                    int parent = -1;
                    for (int p = 0; p < pes; ++p)
                        if (router_arcs[edge.source][p][cursor] && solver.val(router_arcs[edge.source][p][cursor]) > 0) {
                            require(parent == -1, "Router model gives a source two parents");
                            parent = p;
                        }
                    require(parent >= 0, "Router model contains a disconnected delivery");
                    cursor = parent;
                }
                result.paths[e].push_back(source);
                result.paths[e].insert(result.paths[e].end(), branch.rbegin(), branch.rend());
                result.paths[e].push_back(target);
            }
            validateMapping(graph, topology, options, result);
            for (int load : result.router_load) result.routing_cost += load;
            return result;
        }
        for (std::size_t e = 0; e < y.size(); ++e) {
            for (std::size_t j = 0; j < y[e].size(); ++j) {
                const bool chosen = solver.val(y[e][j]) > 0;
                if (chosen) {
                    require(result.paths[e].empty(), "SAT model selects two paths for an edge");
                    result.paths[e] = paths[route_indices[e][j]];
                    result.selected_path_indices[e] = route_indices[e][j];
                }
            }
        }

        validateMapping(graph, topology, options, result);
        for (const auto& row : result.forwarding)
            result.routing_cost += static_cast<int>(std::count(row.begin(), row.end(), 1));
        return result;
    }
};

SATModel::SATModel(const Graph& graph, const Topology& topology, const Options& options)
    : impl_(new Impl(graph, topology, options)) {}
SATModel::~SATModel() = default;
CNFEncoder& SATModel::encoder() { return impl_->cnf; }
CaDiCaL::Solver& SATModel::solver() { return impl_->solver; }
const std::vector<int>& SATModel::routingVariables() const { return impl_->routing; }

int SATModel::solve(double timeout_seconds) {
    const auto start = Clock::now();
    Deadline deadline(timeout_seconds);
    impl_->solver.connect_terminator(&deadline);
    const int status = impl_->solver.solve();
    impl_->solver.disconnect_terminator();
    impl_->result.solve_seconds += secondsSince(start);
    return status;
}

MappingResult SATModel::decode(int status) const { return impl_->decode(status); }

void SATModel::writeAssignment(const MappingResult& result) const {
    if (impl_->options.assignment_path.empty()) return;
    std::ofstream assignment(impl_->options.assignment_path);
    require(assignment.is_open(), "Cannot write assignment: " + impl_->options.assignment_path);
    assignment << "s " << statusName(result.status) << '\n';
    if (result.status != Status::sat) return;
    for (int u = 0; u < impl_->nodes; ++u) {
        for (int p = 0; p < impl_->pes; ++p) {
            assignment << "x[" << u * impl_->pes + p << "]=" << (result.placement[u] == p)
                       << " # var " << impl_->x[u][p] << '\n';
            assignment << (impl_->options.router ? "r[" : "z[") << u * impl_->pes + p << "]="
                       << static_cast<int>(impl_->options.router ? result.router_forwarding[u][p] : result.forwarding[u][p])
                       << " # var " << impl_->z[u][p] << '\n';
        }
    }
    for (std::size_t e = 0; e < impl_->y.size(); ++e) {
        for (std::size_t j = 0; j < impl_->y[e].size(); ++j) {
            assignment << "y[" << e << "," << impl_->route_indices[e][j] << "]="
                       << (result.selected_path_indices[e] == impl_->route_indices[e][j])
                       << " # var " << impl_->y[e][j] << '\n';
        }
    }
    require(static_cast<bool>(assignment), "Failed writing assignment");
}

void SATModel::writeDimacs() const {
    if (!impl_->options.cnf_path.empty()) impl_->cnf.writeDimacs(impl_->options.cnf_path);
}

MappingResult solve(const Graph& graph, const Topology& topology, const Options& options) {
    SATModel model(graph, topology, options);
    const int status = model.solve(options.time_limit_seconds);
    auto result = model.decode(status);
    model.writeAssignment(result);
    return result;
}
#endif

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
        output << "SAT status: " << statusName(result.status) << "\nNo mapping produced.\n";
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
        output << "]\nmapping dumped over!\nSAT status: SATISFIABLE\n";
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

} // namespace sat
} // namespace ariadne
