#include "SATMapperMinRouting.h"
#include <cstdio>
#include "cadical.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int parseInteger(const std::string& value, const std::string& option) {
    std::size_t used = 0;
    int result = std::stoi(value, &used);
    if (used != value.size()) throw std::runtime_error("Invalid integer for " + option);
    return result;
}


void saveMap(const std::string& path, const ariadne::sat::Graph& graph,
             const ariadne::sat::MappingResult& result) {
    const std::string temporary = path + ".tmp";
    ariadne::sat::writeMapping(temporary, graph, result);
    if (std::rename(temporary.c_str(), path.c_str()))
        throw std::runtime_error("Cannot atomically save mapping: " + path);
}

void help() {
    std::cout
        << "Usage: satmapper_minrouting --dot FILE [options]\n"
        << "  --cgra N          Square PE count (default 36 = 6x6)\n"
        << "  --upper N         Operations + forwarding per PE (default 16)\n"
        << "  --max-fanout N    Split fanout with route nodes (default 4, 0 disables)\n"
        << "  --max-route N     Maximum route hops (default 2)\n"
        << "  --time-limit SEC  Encoding + all solves budget (default 1000, 0 unlimited)\n"
        << "  --ls-count N      Last N PEs support memory operations\n"
        << "                    Default: last 2 rows if upper>1, otherwise all\n"
        << "  --topology FILE   Directed matrix; 1 means a link (CGRA_shape.txt supported)\n"
        << "  --output PREFIX   Write PREFIX.sat.map and PREFIX.sat.txt (default DOT path)\n"
        << "  --json FILE       Write machine-readable statistics\n"
        << "  --dump-cnf FILE   Write best-bound DIMACS and FILE.vars\n"
        << "  --no-assignment   Skip the full x/y/z assignment dump\n"
        << "  --verbose         Enable CaDiCaL logging\n"
        << "Exit codes: 0 SAT, 2 UNSAT, 3 UNKNOWN, 1 input/output error.\n"
        << "Objective: minimize distinct forwarding operations (sum Z). Model: static placement/routing; no cycle/II or link bandwidth constraints.\n";
}

} // namespace

int main(int argc, char** argv) {
    const auto start = std::chrono::steady_clock::now();
    try {
        ariadne::sat::Options options;
        std::string dot, output, topology_path, json_path;
        int pe_count = 36, ls_count = -1, max_fanout = 4;
        bool no_assignment = false;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--help" || arg == "-h") { help(); return 0; }
            if (arg == "--verbose") { options.verbose = true; continue; }
            if (arg == "--no-assignment") { no_assignment = true; continue; }
            if (i + 1 >= argc) throw std::runtime_error("Missing value for " + arg);
            const std::string value = argv[++i];
            if (arg == "--dot") dot = value;
            else if (arg == "--cgra") pe_count = parseInteger(value, arg);
            else if (arg == "--upper") options.upper = parseInteger(value, arg);
            else if (arg == "--max-fanout") max_fanout = parseInteger(value, arg);
            else if (arg == "--max-route") options.max_route = parseInteger(value, arg);
            else if (arg == "--ls-count") {
                ls_count = parseInteger(value, arg);
                if (ls_count < 0) throw std::runtime_error("ls-count must be nonnegative");
            }
            else if (arg == "--time-limit") {
                std::size_t used = 0;
                options.time_limit_seconds = std::stod(value, &used);
                if (used != value.size() || !std::isfinite(options.time_limit_seconds) ||
                    options.time_limit_seconds < 0) throw std::runtime_error("Invalid time-limit");
            }
            else if (arg == "--topology") topology_path = value;
            else if (arg == "--output") output = value;
            else if (arg == "--json") json_path = value;
            else if (arg == "--dump-cnf") options.cnf_path = value;
            else throw std::runtime_error("Unknown option: " + arg);
        }
        if (dot.empty()) { help(); throw std::runtime_error("--dot is required"); }
        if (output.empty()) output = dot;
        if (!no_assignment) options.assignment_path = output + ".sat.txt";
        const auto parse_start = std::chrono::steady_clock::now();
        const auto graph = ariadne::sat::readDotFile(dot, max_fanout);
        ariadne::sat::Topology topology;
        if (topology_path.empty()) {
            if (pe_count <= 0) throw std::runtime_error("PE count must be positive");
            if (ls_count < 0) ls_count = options.upper > 1
                ? 2 * static_cast<int>(std::sqrt(pe_count)) : pe_count;
            topology = ariadne::sat::makeDefaultTopology(pe_count, ls_count);
        } else {
            topology = ariadne::sat::readTopologyFile(topology_path, ls_count);
            pe_count = static_cast<int>(topology.links.size());
        }
        const double parse_seconds = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - parse_start).count();
        std::cout << "[sat] CaDiCaL " << CaDiCaL::Solver::version()
                  << " nodes=" << graph.nodes.size() << " edges=" << graph.edges.size()
                  << " PEs=" << pe_count << " upper=" << options.upper
                  << " max-route=" << options.max_route
                  << " time-limit=" << options.time_limit_seconds << "s\n" << std::flush;
        options.on_incumbent = [&](const ariadne::sat::MappingResult& best) {
            saveMap(output + ".sat.map", graph, best);
            const std::string checkpoint = output + ".checkpoint.json";
            std::ofstream json(checkpoint + ".tmp");
            json << std::fixed << std::setprecision(6)
                 << "{\n  \"status\": \"SATISFIABLE\",\n  \"validation\": \"PASS\","
                 << "\n  \"snapshot\": true,\n  \"routing_optimization\": true,"
                 << "\n  \"routing_optimal\": " << (best.routing_optimal ? "true" : "false")
                 << ",\n  \"routing_cost\": " << best.routing_cost
                 << ",\n  \"routing_lower_bound\": " << best.routing_lower_bound
                 << ",\n  \"optimization_calls\": " << best.optimization_calls
                 << ",\n  \"nodes\": " << graph.nodes.size()
                 << ",\n  \"original_nodes\": " << graph.original_ops.size()
                 << ",\n  \"edges\": " << graph.edges.size()
                 << ",\n  \"pe_count\": " << pe_count
                 << ",\n  \"upper\": " << options.upper
                 << ",\n  \"max_fanout\": " << max_fanout
                 << ",\n  \"max_route\": " << options.max_route
                 << ",\n  \"variables\": " << best.variables
                 << ",\n  \"clauses\": " << best.clauses
                 << ",\n  \"parse_seconds\": " << parse_seconds
                 << ",\n  \"encode_seconds\": " << best.encode_seconds
                 << ",\n  \"solve_seconds\": " << best.solve_seconds
                 << ",\n  \"total_seconds\": " << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count()
                 << ",\n  \"forwarding\": " << best.routing_cost
                 << ",\n  \"max_pe_load\": " << *std::max_element(best.resource_load.begin(), best.resource_load.end())
                 << "\n}\n";
            json.close();
            if (!json || std::rename((checkpoint + ".tmp").c_str(), checkpoint.c_str()))
                throw std::runtime_error("Cannot save routing checkpoint");
            std::cout << "[min-routing] best=" << best.routing_cost << " lower="
                      << best.routing_lower_bound << " optimal=" << best.routing_optimal << '\n' << std::flush;
        };
        const auto result = ariadne::sat::solveMinRouting(graph, topology, options);
        saveMap(output + ".sat.map", graph, result);
        const double total_seconds = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        const int max_load = result.resource_load.empty() ? 0
            : *std::max_element(result.resource_load.begin(), result.resource_load.end());
        int forwarding = 0;
        for (const auto& row : result.forwarding)
            forwarding += static_cast<int>(std::count(row.begin(), row.end(), 1));
        std::cout << std::fixed << std::setprecision(6)
                  << "s " << ariadne::sat::statusName(result.status)
                  << "\n[sat] parse=" << parse_seconds << "s encode=" << result.encode_seconds << "s solve="
                  << result.solve_seconds << "s total=" << total_seconds << "s"
                  << " variables=" << result.variables << " clauses=" << result.clauses << '\n';
        if (result.status == ariadne::sat::Status::sat)
            std::cout << "[sat] validation=PASS max-PE-load=" << max_load
                      << " forwarding=" << forwarding << " mapping=" << output << ".sat.map\n";
        if (!json_path.empty()) {
            std::ofstream json(json_path);
            if (!json) throw std::runtime_error("Cannot write statistics: " + json_path);
            json << std::fixed << std::setprecision(6)
                 << "{\n  \"status\": \"" << ariadne::sat::statusName(result.status)
                 << "\",\n  \"validation\": \""
                 << (result.status == ariadne::sat::Status::sat ? "PASS" : "N/A")
                 << "\",\n  \"solver\": \"CaDiCaL " << CaDiCaL::Solver::version()
                 << "\",\n  \"nodes\": " << graph.nodes.size()
                 << ",\n  \"original_nodes\": " << graph.original_ops.size()
                 << ",\n  \"edges\": " << graph.edges.size()
                 << ",\n  \"pe_count\": " << pe_count
                 << ",\n  \"ls_count\": " << std::count_if(topology.ls_pe.begin(), topology.ls_pe.end(), [](int p){return p != 0;})
                 << ",\n  \"upper\": " << options.upper
                 << ",\n  \"max_route\": " << options.max_route
                 << ",\n  \"max_fanout\": " << max_fanout
                 << ",\n  \"time_limit_seconds\": " << options.time_limit_seconds
                 << ",\n  \"variables\": " << result.variables
                 << ",\n  \"clauses\": " << result.clauses
                 << ",\n  \"candidate_paths\": " << result.candidate_paths
                 << ",\n  \"parse_seconds\": " << parse_seconds
                 << ",\n  \"encode_seconds\": " << result.encode_seconds
                 << ",\n  \"solve_seconds\": " << result.solve_seconds
                 << ",\n  \"total_seconds\": " << total_seconds
                 << ",\n  \"routing_optimization\": true"
                 << ",\n  \"snapshot\": false"
                 << ",\n  \"routing_optimal\": " << (result.routing_optimal ? "true" : "false")
                 << ",\n  \"routing_cost\": " << result.routing_cost
                 << ",\n  \"routing_lower_bound\": " << result.routing_lower_bound
                 << ",\n  \"optimization_calls\": " << result.optimization_calls
                 << ",\n  \"forwarding\": " << forwarding
                 << ",\n  \"max_pe_load\": " << max_load << "\n}\n";
            if (!json) throw std::runtime_error("Failed writing statistics");
        }
        return result.status == ariadne::sat::Status::sat ? 0
            : result.status == ariadne::sat::Status::unsat ? 2 : 3;
    } catch (const std::exception& error) {
        std::cerr << "[sat] ERROR: " << error.what() << '\n';
        return 1;
    }
}
