#include "cnf.h"
#include "ILPRouterMapper.h"
#include "clustering.h"
#include <chrono>
#include <iomanip>
#include <stdexcept>

namespace ariadne { namespace ilp {
LegacyMeshRuntime& legacyMeshRuntime() {
    static LegacyMeshRuntime runtime;
    return runtime;
}
namespace {
using Clock = std::chrono::steady_clock;
int integer(const std::string& value) {
    std::size_t used = 0;
    int result = std::stoi(value, &used);
    if (used != value.size()) throw std::runtime_error("Invalid integer: " + value);
    return result;
}
double number(const std::string& value) {
    std::size_t used = 0;
    double result = std::stod(value, &used);
    if (used != value.size() || !std::isfinite(result))
        throw std::runtime_error("Invalid number: " + value);
    return result;
}
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
void help() {
    std::cout << "Usage: mapBackend --ilp 1 --infile FILE [options]\n"
        "  --ilp 0                  Original MCTS (default); other options pass unchanged\n"
        "  --router 0|1             Legacy mesh ILP or dedicated router ILP (default 0)\n"
        "  --router-like 0|1|2      12/8/4 wrapping neighbours (default 1)\n"
        "  --cgra_len N --upper N   PE count and instruction capacity (default 36/16)\n"
        "  --max N                 Maximum fanout (default 4; 0 disables splitting)\n"
        "  --max-route N           Mesh links / router-to-router links (defaults 2 / 3)\n"
        "  --router-slots N        Router source tags (default 16)\n"
        "  --threads N             Gurobi solver threads (default 1, must be positive)\n"
        "  --time-limit SEC        Gurobi TimeLimit (defaults mesh 1800 / router 2000)\n"
        "  --ls-count N            Last N PEs support LS (default last two rows)\n"
        "  --II 1 --cluster 0      Supported ILP execution mode\n"
        "  --topology FILE         Optional directed matrix; 1 means a physical link\n"
        "  --output PREFIX         PREFIX.ilp.map/.ilp.txt (default input filename)\n"
        "  --json FILE --verbose   Optional report and router solver log\n"
        "  --dump-model FILE.lp    Optional router ILP model\n"
        "  Aliases: --dot, --cgra, --max-fanout, --time-out, --timeout\n"
        "  Both --option value and --option=value are accepted.\n"
        "  Exit codes: 0 exported feasible map; 2 infeasible; 3 unknown; 1 error.\n";
}
std::string canonical(std::string key) {
    if (key == "--dot") return "--infile";
    if (key == "--cgra") return "--cgra_len";
    if (key == "--max-fanout") return "--max";
    if (key == "--timeout" || key == "--time-out") return "--time-limit";
    return key;
}
void copyFile(const std::string& from, const std::string& to) {
    if (from == to) return;
    std::ifstream input(from, std::ios::binary);
    require(input.is_open(), "Cannot read mesh ILP output");
    std::ofstream output(to, std::ios::binary);
    output << input.rdbuf();
    require(!input.bad() && static_cast<bool>(output), "Cannot copy mesh ILP output");
}
void writeStatus(const std::string& prefix, mapping::Status status) {
    std::ofstream map(prefix + ".ilp.map"), assignment(prefix + ".ilp.txt");
    map << "ILP status: " << mapping::statusName(status) << "\nNo mapping produced.\n";
    assignment << "s " << mapping::statusName(status) << '\n';
    require(static_cast<bool>(map) && static_cast<bool>(assignment), "Cannot write mesh ILP status");
}
}

int runILPBackend(int argc, char** argv) {
    const auto start = Clock::now();
    try {
        Options options;
        bool router = false, route_set = false, time_set = false;
        int pes = 36, ls = -1, fanout = 4, kind = 1, ii = 1, cluster = 0;
        std::string dot, prefix, json, topology_file;
        std::set<std::string> seen;
        for (int i = 1; i < argc; ++i) {
            std::string key = argv[i], value;
            if (key == "--help" || key == "-h") { help(); return 0; }
            if (key == "--verbose") { options.verbose = true; continue; }
            auto equal = key.find('=');
            if (equal != std::string::npos) {
                value = key.substr(equal + 1); key.resize(equal);
            } else {
                if (++i == argc) throw std::runtime_error("Missing value: " + key);
                value = argv[i];
            }
            key = canonical(key);
            require(seen.insert(key).second, "Duplicate ILP option (including aliases)");
            if (key == "--infile") dot = value;
            else if (key == "--cgra_len") pes = integer(value);
            else if (key == "--upper") options.upper = integer(value);
            else if (key == "--ls-count") { ls = integer(value); require(ls >= 0, "Negative ls-count"); }
            else if (key == "--max") fanout = integer(value);
            else if (key == "--max-route") { options.max_route = integer(value); route_set = true; }
            else if (key == "--router") {
                int v = integer(value); require(v == 0 || v == 1, "--router must be 0 or 1"); router = v == 1;
            }
            else if (key == "--router-like") kind = integer(value);
            else if (key == "--router-slots") options.router_slots = integer(value);
            else if (key == "--threads") options.threads = integer(value);
            else if (key == "--time-limit") { options.time_limit_seconds = number(value); time_set = true; }
            else if (key == "--II") ii = integer(value);
            else if (key == "--cluster") cluster = integer(value);
            else if (key == "--output") prefix = value;
            else if (key == "--json") json = value;
            else if (key == "--topology") topology_file = value;
            else if (key == "--dump-model") options.model_path = value;
            else throw std::runtime_error("Unknown ILP option: " + key);
        }
        require(!dot.empty(), "--infile is required for ILP");
        require(ii == 1 && cluster == 0, "ILP supports --II 1 --cluster 0");
        require(pes > 0 && options.upper > 0, "PE count and upper must be positive");
        require(kind >= 0 && kind <= 2, "router-like must be 0, 1 or 2");
        require(fanout == 0 || fanout >= 2, "max-fanout must be 0 or at least 2");
        require(options.threads > 0, "ILP threads must be positive");
        require(router || options.model_path.empty(), "--dump-model is supported by router ILP");
        if (!route_set) options.max_route = router ? 3 : 2;
        if (!time_set) options.time_limit_seconds = router ? 2000 : 1800;
        require(options.max_route > 0, "max-route must be positive");
        require(options.time_limit_seconds > 0, "time-limit must be positive");
        if (router) require(options.router_slots > 1 &&
            (options.router_slots & (options.router_slots - 1)) == 0,
            "router-slots must be a power of two greater than one");
        if (prefix.empty()) prefix = dot;
        options.assignment_path = prefix + ".ilp.txt";

        // Graph parsing also rejects a missing/malformed DOT before the legacy entry.
        auto graph = mapping::readDotFile(dot, fanout);
        Utils utils;
        mapping::Topology topology;
        if (!topology_file.empty()) {
            topology = mapping::readTopologyFile(topology_file, ls);
            pes = static_cast<int>(topology.links.size());
        } else {
            const int width = static_cast<int>(std::sqrt(pes));
            require(width * width == pes, "cgra_len must be a perfect square");
            if (ls < 0) ls = options.upper > 1 ? 2 * width : pes;
            require(ls <= pes, "LS count exceeds PE count");
            topology.links = utils.generate_CGRA(pes, kind, 0, 0);
            topology.ls_pe = utils.generate_LS(pes, ls);
        }
        std::cout << "[backend] ILP=1 solver=Gurobi router=" << router << " router-like=" << kind
            << " max-fanout=" << fanout << " max-route=" << options.max_route
            << " threads=" << options.threads << " time-limit=" << options.time_limit_seconds << '\n' << std::flush;
        mapping::Status status;
        int solver_status = 0, variables = 0, constraints = 0;
        double encode_seconds = 0, solve_seconds = 0;
        if (router) {
            auto answer = solveRouter(graph, topology, options);
            status = answer.mapping.status;
            solver_status = answer.solver_status;
            variables = answer.mapping.variables; constraints = answer.constraints;
            encode_seconds = answer.mapping.encode_seconds; solve_seconds = answer.mapping.solve_seconds;
            if (status == mapping::Status::sat)
                mapping::writeMapping(prefix + ".ilp.map", graph, answer.mapping);
            else writeStatus(prefix, status);
        } else {
            auto& runtime = legacyMeshRuntime();
            runtime = LegacyMeshRuntime{};
            runtime.max_route = options.max_route;
            runtime.threads = options.threads;
            runtime.time_limit_seconds = options.time_limit_seconds;
            // CNF.cpp uses MAXPENALTY for a missing link. Convert imported matrices.
            for (auto& row : topology.links) for (int& link : row)
                if (link != 1) link = MAXPENALTY;
            utils.parse_dotCNF(dot, fanout, topology.links, topology.ls_pe, options.upper);
            solver_status = runtime.solver_status;
            if (runtime.solution_count > 0) {
                require(runtime.map_written, "Legacy mesh ILP failed exporting its solution");
                status = mapping::Status::sat;
                copyFile(dot + ".ilp.map", prefix + ".ilp.map");
                copyFile(dot + ".ilp.txt", prefix + ".ilp.txt");
            } else {
                require(solver_status != 0, "Legacy mesh ILP failed before solver completion");
                status = solver_status == GRB_INFEASIBLE ? mapping::Status::unsat : mapping::Status::unknown;
                writeStatus(dot, status);
                if (prefix != dot) writeStatus(prefix, status);
            }
        }
        const double total = std::chrono::duration<double>(Clock::now() - start).count();
        std::cout << std::fixed << std::setprecision(6) << "s " << mapping::statusName(status)
            << "\n[ilp] total=" << total << " solver-status=" << solver_status << '\n';
        const char* validation = status != mapping::Status::sat ? "N/A" : router ? "PASS" : "LEGACY_EXPORT";
        if (!json.empty()) {
            std::ofstream out(json);
            out << std::fixed << std::setprecision(6) << "{\n  \"solver\": \"Gurobi\",\n  \"router\": "
                << (router ? "true" : "false") << ",\n  \"status\": \"" << mapping::statusName(status)
                << "\",\n  \"solver_status\": " << solver_status << ",\n  \"validation\": \"" << validation
                << "\",\n  \"max_route\": " << options.max_route << ",\n  \"max_fanout\": " << fanout
                << ",\n  \"router_like\": " << kind << ",\n  \"router_slots\": " << options.router_slots
                << ",\n  \"pe_count\": " << pes << ",\n  \"upper\": " << options.upper
                << ",\n  \"threads\": " << options.threads << ",\n  \"time_limit_seconds\": " << options.time_limit_seconds
                << ",\n  \"variables\": " << variables << ",\n  \"constraints\": " << constraints
                << ",\n  \"encode_seconds\": " << encode_seconds << ",\n  \"solve_seconds\": " << solve_seconds
                << ",\n  \"total_seconds\": " << total << "\n}\n";
            require(static_cast<bool>(out), "Failed writing ILP JSON");
        }
        return status == mapping::Status::sat ? 0 : status == mapping::Status::unsat ? 2 : 3;
    } catch (const GRBException& e) {
        std::cerr << "[ilp] Gurobi error " << e.getErrorCode() << ": " << e.getMessage() << '\n'; return 1;
    } catch (const std::exception& e) {
        std::cerr << "[ilp] ERROR: " << e.what() << '\n'; return 1;
    }
}
} }
