#pragma once

#include <cstdint>
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace CaDiCaL { class Solver; }

namespace ariadne {
namespace sat {

struct Node {
    int original_id = 0;
    std::string name;
    std::string opcode;
    int level = 0;
    int inner = 0;
    int depth = 0;
    std::vector<int> can_parallel;
    bool generated = false;
    bool isMemory() const;
};

struct Edge {
    int source = 0;
    int target = 0;
    int operand = 0;
};

struct Graph {
    std::vector<Node> nodes;
    std::vector<Edge> edges;
    std::vector<int> original_ops;
};

struct Topology {
    // Exactly 1 denotes a directed link, including a local PE-to-itself link.
    std::vector<std::vector<int>> links;
    std::vector<int> ls_pe;
};

struct MappingResult;

struct Options {
    int upper = 16;
    int max_route = 2; // Maximum number of links in a candidate path.
    bool router = false; // Separate router trees; max_route counts router-to-router links.
    int router_slots = 16;
    double time_limit_seconds = 1000.0;
    bool verbose = false;
    std::string cnf_path; // Optional original CNF and <cnf_path>.vars index.
    std::string assignment_path; // Optional x/y/z values, or UNSAT/UNKNOWN status.
    std::function<void(const MappingResult&)> on_incumbent;
};

enum class Status { sat, unsat, unknown };

struct MappingResult {
    Status status = Status::unknown;
    bool router = false;
    std::vector<int> placement;
    std::vector<std::vector<int>> paths; // One complete path per DFG edge.
    std::vector<int> selected_path_indices;
    std::vector<std::vector<unsigned char>> forwarding; // [source node][PE].
    std::vector<int> operation_load;
    std::vector<int> resource_load; // Operations plus distinct source forwarding.
    std::vector<std::vector<unsigned char>> router_forwarding; // [source node][router], including injection/ejection.
    std::vector<int> router_load; // Distinct source tags; independent of PE capacity.
    int variables = 0;
    std::uint64_t clauses = 0;
    std::size_t candidate_paths = 0;
    double encode_seconds = 0;
    double solve_seconds = 0;
    bool routing_optimization = false;
    bool routing_optimal = false;
    int routing_cost = 0;
    int routing_lower_bound = 0;
    int optimization_calls = 0;
};

// A small reusable CNF encoder. IDs come from CaDiCaL's declaration API,
// so primary and auxiliary variables never overlap, even with BVA enabled.
class CNFEncoder {
public:
    explicit CNFEncoder(CaDiCaL::Solver& solver, bool record = false);
    int newVariable();
    void addClause(const std::vector<int>& literals);
    void atMost(const std::vector<int>& literals, int bound);
    void exactlyOne(const std::vector<int>& literals);
    void writeDimacs(const std::string& path) const;
    int variables() const { return variables_; }
    std::uint64_t clauses() const { return clauses_; }

private:
    CaDiCaL::Solver& solver_;
    bool record_;
    int variables_ = 0;
    std::uint64_t clauses_ = 0;
    std::vector<std::vector<int>> recorded_;
};

// DOT subset used by this project: node/edge declarations on separate lines.
// Constants and their outgoing edges are removed. 0 disables fanout splitting;
// otherwise max_fanout must be at least 2.
Graph readDot(std::istream& input, int max_fanout = 4);
Graph readDotFile(const std::string& path, int max_fanout = 4);
Topology makeDefaultTopology(int pe_count, int ls_count);
Topology makeRouterTopology(int pe_count, int ls_count, int kind);
Topology readTopologyFile(const std::string& path, int ls_count);
MappingResult solve(const Graph& graph, const Topology& topology,
                    const Options& options = Options{});
// Throws on an invalid result; checks resources independently of the SAT model.
void validateMapping(const Graph& graph, const Topology& topology,
                     const Options& options, const MappingResult& result);
void writeMapping(const std::string& path, const Graph& graph,
                  const MappingResult& result);
const char* statusName(Status status);

} // namespace sat
} // namespace ariadne
