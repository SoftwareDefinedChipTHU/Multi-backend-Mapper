#include "montecarlo.h"
#include "frontier_guard.h"
#include "multithreading.h"
#include <iomanip>
#include <limits>
//#ifdef _DEBUG
//#define _CRTDBG_MAP_ALLOC
//#include <crtdbg.h>
//#endif
// USEILP remains a build-time switch; cluster and thread modes are runtime CLI options.



namespace {
enum class MappingAttemptResult {
	succeeded,
	retryable_failure,
	fatal_failure
};

const char* routeCostModeName(RouteCostMode mode) {
	return mode == RouteCostMode::Smooth ? "smooth" : "piecewise";
}

MappingAttemptResult RunMapperAttempt(
	const std::string& parse_file,
	int upper,
	int cgra_len,
	int maxFanOut,
	int multiple,
	int sim_num,
	int II,
	int rangesNum,
	int splitsNum,
	int averageInst,
	bool use_cluster,
	const ariadne::parallel::ParallelMctsOptions& mcts_options,
	bool high_quality,
	RouteCostMode route_cost_mode,
	bool rollout_routing,
	bool child_lookahead,
	bool commit_fallback,
	bool autoB,
	bool frontier_guard,
	int backtrack_depth,
	int backtrack_stride,
	bool remainestimate,
	bool longcut,
	const MctsParameters& parameters, const RouterOptions& router) {
	//_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
	std::cout << "[mapper] attempt HIGHQ=" << (high_quality ? 1 : 0)
		<< " route-cost-mode=" << routeCostModeName(route_cost_mode)
		<< " cluster=" << (use_cluster ? 1 : 0) << std::endl;
	Env* newEnv = new Env(
		parse_file, cgra_len, 0, maxFanOut, upper, II, high_quality, route_cost_mode, longcut, router);

	newEnv->useCluster = use_cluster ? 1 : 0;
	newEnv->rollout_routing = rollout_routing;
	newEnv->child_lookahead = child_lookahead;
	newEnv->commit_fallback = commit_fallback;
	newEnv->autoB = autoB;
	newEnv->parameters = parameters;
	newEnv->frontier_guard = frontier_guard;
	newEnv->remainestimate = remainestimate;
	newEnv->backtrack_depth = backtrack_depth;
	newEnv->backtrack_stride = backtrack_stride;
	newEnv->II = II;
	if (frontier_guard || backtrack_depth > 0) {
		const std::string error = ariadne::frontier::configuration_error(*newEnv);
		if (!error.empty()) {
			std::cerr << "[frontier-guard] " << error << std::endl;
			delete newEnv;
			return MappingAttemptResult::fatal_failure;
		}
	}
	int sim_number = sim_num;
	std::fstream f;
	f.open(parse_file + ".II", std::ios::out);
	f.close();
	f.open(parse_file + "Q.II", std::ios::out);
	f.close();
	if (newEnv->num_nodes > cgra_len * upper * II) {
		std::cout << "Too many nodes\n";
		delete newEnv;
		return MappingAttemptResult::fatal_failure;
	}
	else if (USEILP) {
		clock_t s, e;
		s = clock();
		newEnv->myutil.parse_dotCNF(parse_file, maxFanOut, newEnv->cgra_type, newEnv->lspe, newEnv->upper);
		e = clock();
		double total_time = double(e - s) / CLOCKS_PER_SEC * 1000;//ms
		std::cout << "ILP consums " << total_time << "ms\n";
		delete newEnv;
		return MappingAttemptResult::succeeded;
	}
	else {
		int result = 0;
		Env* baseEnv = newEnv;
		newEnv = nullptr;
		clock_t s0, e0;
		s0 = clock();
		for (int i = 0; i < rangesNum; i++) {
			if (use_cluster) {
				newEnv = new Env(
					parse_file, cgra_len, 0, UPPEROUT, upper, II, high_quality, route_cost_mode, longcut, router);
				newEnv->useCluster = 1;
				newEnv->rollout_routing = rollout_routing;
				newEnv->child_lookahead = child_lookahead;
				newEnv->commit_fallback = commit_fallback;
				newEnv->autoB = autoB;
				newEnv->parameters = parameters;
				newEnv->frontier_guard = frontier_guard;
				newEnv->remainestimate = remainestimate;
				newEnv->backtrack_depth = backtrack_depth;
				newEnv->backtrack_stride = backtrack_stride;
				if (newEnv->opnodes_list.empty()) {
					std::cout << "No mappable nodes were parsed\n";
					delete newEnv;
					delete baseEnv;
					return MappingAttemptResult::fatal_failure;
				}
				newEnv->sc.ori.clear();
				newEnv->sc.ori = newEnv->oriop;
				std::cout << "use cluster\n";
				int kcharater = 8;
				int clusterNum = newEnv->opnodes_list.size() / averageInst;
				if (newEnv->opnodes_list.size() % averageInst != 0) {
					clusterNum = clusterNum + 1;
				}
				int cgraOut = 0;
				for (int p = 0; p < newEnv->cgra_type[0].size(); p++) {
					if (newEnv->cgra_type[0][p] < MAXPENALTY) {
						cgraOut++;
					}
				}
				std::cout << "Try clustering " << clusterNum << " among "
					<< newEnv->opnodes_list.size() << " nodes with averageInst "
					<< averageInst << "\n";
				//newEnv->sc.NCut(kcharater, clusterNum, upper, cgraOut, newEnv->opnodes_list);
				//newEnv->sc.SeqCut(upper, clusterNum, averageInst, newEnv->opnodes_list);
				newEnv->splits = splitsNum;
				clock_t start, end;
				start = clock();
				newEnv->sc.LDGPartitioner(upper, clusterNum, cgraOut, newEnv->opnodes_list);
				//newEnv->sc.ILPPartition(upper, clusterNum, averageInst, newEnv->opnodes_list);
				newEnv->opnodes_list = newEnv->sc.dumpTasks(clusterNum, cgraOut, newEnv->oriop, newEnv->immop, newEnv->finalop);
				newEnv->sc.cuttingOut(splitsNum, newEnv->cgra_len, upper, newEnv->opnodes_list, newEnv->oriop, newEnv->immop, newEnv->finalop);
				newEnv->adoptTaskGraphNodes(newEnv->opnodes_list);
				end = clock();
				double total_time = double(end - start) / CLOCKS_PER_SEC * 1000;//ms
				std::cout << "cluster consums " << total_time << "ms\n";
				newEnv->num_nodes = newEnv->opnodes_list.size();
				if (newEnv->op_mapping_list.size() < static_cast<std::size_t>(newEnv->num_nodes)) {
					newEnv->op_mapping_list.resize(
						static_cast<std::size_t>(newEnv->num_nodes),
						std::vector<int>{ -1, -1 });
				}
			}
			else {
				// Every MCTS run mutates and owns its Env. Clone the same pristine
				// base state for independent retries without reparsing the DOT.
				newEnv = baseEnv->envCopy();
			}

			if (newEnv->opnodes_list.empty()) {
				std::cout << "No mappable nodes were parsed\n";
				delete newEnv;
				delete baseEnv;
				return MappingAttemptResult::fatal_failure;
			}
			std::cout << "Number of edges " << newEnv->opnodes_list[0]->total_unique_edges << std::endl;
			std::cout << "Number of nodes " << newEnv->num_nodes << std::endl;
			if (mcts_options.worker_count > 1u) {
				MULNode* root = new MULNode(newEnv);
				newEnv = nullptr;
				MULMonteCarloTreeSearch* mc =
					new MULMonteCarloTreeSearch(root, mcts_options);
				std::cout << "Mapping Attempt Number " << i << std::endl;
				int u = mc->find_solution(sim_number, cgra_len, 0, 1);
				if (u == 1) {
					result = 1;
					if (multiple == 0) {
						std::cout << "Mapping succeed\n";
						break;
					}
				}
			}
			else {
				Node* root = new Node(newEnv);
				newEnv = nullptr;
				MonteCarloTreeSearch mc(root);
				std::cout << "Mapping Attempt Number " << i << std::endl;
				int u = mc.find_solution(sim_number, cgra_len, 0, 1);
				if (u == 1) {
					result = 1;
					if (multiple == 0) {
						std::cout << "Mapping succeed\n";
						break;
					}
				}
			}
		}
		e0 = clock();
		double total_time0 = double(e0 - s0) / CLOCKS_PER_SEC * 1000;//ms
		std::cout << "total multiple run consumes " << total_time0 << "ms\n";
		delete newEnv;
		delete baseEnv;
		return result == 1
			? MappingAttemptResult::succeeded
			: MappingAttemptResult::retryable_failure;
	}
}
}

int RunMapper(
	std::string parse_file,
	int upper,
	int cgra_len,
	int maxFanOut,
	int multiple,
	int sim_num,
	int II,
	int rangesNum,
	int splitsNum,
	int averageInst,
	bool use_cluster,
	const ariadne::parallel::ParallelMctsOptions& mcts_options,
	bool highq_only,
	RouteCostMode route_cost_mode,
	bool rollout_routing,
	bool child_lookahead,
	bool commit_fallback,
	bool autoB,
	bool frontier_guard,
	int backtrack_depth,
	int backtrack_stride,
	bool remainestimate,
	bool longcut,
	const MctsParameters& parameters, const RouterOptions& router) {
	if (highq_only) {
		if (II != 1) {
			std::cout << "[mapper] --highq-only requires dynamic mapping with --II 1" << std::endl;
			return 0;
		}
		std::cout << "[mapper] HIGHQ-only mode enabled; skipping HIGHQ=0" << std::endl;
		const MappingAttemptResult high_quality_result =
			RunMapperAttempt(
				parse_file,
				upper,
				cgra_len,
				maxFanOut,
				multiple,
				sim_num,
				II,
				rangesNum,
				splitsNum,
				averageInst,
				use_cluster,
				mcts_options,
				true,
				route_cost_mode,
				rollout_routing,
				child_lookahead,
				commit_fallback,
				autoB,
				frontier_guard, backtrack_depth, backtrack_stride, remainestimate, longcut, parameters, router);
		if (high_quality_result == MappingAttemptResult::succeeded) {
			std::cout << "[mapper] HIGHQ=1 direct attempt succeeded" << std::endl;
			return 1;
		}

		std::cout << "[mapper] HIGHQ=1 direct attempt failed" << std::endl;
		if (high_quality_result == MappingAttemptResult::retryable_failure) {
			std::cout << "Failed mapped!" << std::endl;
		}
		return 0;
	}

	const MappingAttemptResult low_quality_result =
		RunMapperAttempt(
			parse_file,
			upper,
			cgra_len,
			maxFanOut,
			multiple,
			sim_num,
			II,
			rangesNum,
			splitsNum,
			averageInst,
			use_cluster,
			mcts_options,
			false,
			route_cost_mode,
			rollout_routing,
			child_lookahead,
			commit_fallback,
			autoB,
			frontier_guard, backtrack_depth, backtrack_stride, remainestimate, longcut, parameters, router);
	if (low_quality_result == MappingAttemptResult::succeeded) {
		return 1;
	}
	if (low_quality_result == MappingAttemptResult::fatal_failure) {
		return 0;
	}
	if (II != 1) {
		std::cout << "Failed mapped!" << std::endl;
		return 0;
	}

	std::cout
		<< "[mapper] HIGHQ=0 mapping failed; retrying HIGHQ=1 with a fresh environment"
		<< std::endl;
	const MappingAttemptResult high_quality_result =
		RunMapperAttempt(
			parse_file,
			upper,
			cgra_len,
			maxFanOut,
			multiple,
			sim_num,
			II,
			rangesNum,
			splitsNum,
			averageInst,
			use_cluster,
			mcts_options,
			true,
			route_cost_mode,
			rollout_routing,
			child_lookahead,
			commit_fallback,
			autoB,
			frontier_guard, backtrack_depth, backtrack_stride, remainestimate, longcut, parameters, router);
	if (high_quality_result == MappingAttemptResult::succeeded) {
		std::cout << "[mapper] HIGHQ=1 fallback succeeded" << std::endl;
		return 1;
	}

	std::cout << "[mapper] HIGHQ=1 fallback failed" << std::endl;
	std::cout << "Failed mapped!" << std::endl;
	return 0;
}

int main(int argc, char* argv[]) {
	bool highq_only = false;
	int highq_only_count = 0;
	std::vector<char*> filtered_args;
	filtered_args.reserve(argc);
	filtered_args.push_back(argv[0]);
	for (int i = 1; i < argc; ++i) {
		if (std::string(argv[i]) == "--highq-only") {
			highq_only = true;
			++highq_only_count;
		}
		else {
			filtered_args.push_back(argv[i]);
		}
	}
	const int filtered_argc = static_cast<int>(filtered_args.size());
	filtered_args.push_back(nullptr);
	argc = filtered_argc;
	argv = filtered_args.data();

	std::string dotfile = "ataxno.ll.dot";
	int upper = 16;
	int cgra_len = 36;
	int maxFanOut = 4;
	int sim_num = 300;
	int II = 1;
	int rangesNum = 1;
	int splitsNum = 4;
	int averageInst = 8;
	int mcts_threads = -1;
	int use_cluster = 0;
	bool rollout_routing = false;
	bool child_lookahead = false;
	bool commit_fallback = false;
	bool frontier_guard = false;
	bool remainestimate = false;
	RouterOptions router;
	int longcut = 1;
	MctsParameters parameters;
	int backtrack_depth = 0;
	int backtrack_stride = 1;
	bool autoB = false;
	RouteCostMode route_cost_mode = RouteCostMode::Piecewise;

	auto print_help = []() {
		std::cout
			<< "Usage:\n"
			<< "  mapperfirst --infile <file.dot> [options]\n\n"
			<< "Options may appear in any order. Both --option value and --option=value are supported.\n"
			<< "  --infile <file>   Input DOT graph\n"
			<< "  --upper <n>       Instruction capacity per PE (default: 16)\n"
			<< "  --cgra_len <n>    Number of CGRA PEs (default: 36)\n"
			<< "  --max <n>         Maximum fan-out (default: 4; 0 disables fan-out splitting)\n"
			<< "  --longcut <0|1>   Insert preprocessing long-edge nodes (default: 1; 0 disables)\n"
			<< "                     Physical routing during mapping remains available\n"
			<< "  --GAMA <x>        HIGHQ quality-delta weight (default: sqrt(2)/2)\n"
			<< "  --THETA <x>       HIGHQ group-variance weight (default: sqrt(2))\n"
			<< "  --LAMBDA <x>      HIGHQ PE-load dispersion weight (default: sqrt(2)/2)\n"
			<< "  --route_barrier_eta <x>  Smooth routing capacity-barrier weight (default: 1)\n"
			<< "                     Finite nonnegative numbers; 0 disables that penalty\n"
			<< "                     Aliases: --gama, --theta, --lambda, --route-barrier-eta\n"
			<< "  --sim_num <n>     MCTS simulations per decision (default: 300)\n"
			<< "  --II <n>          Initiation interval (default: 1)\n"
			<< "  --rangesNum <n>   Maximum independent mapping attempts per quality level (default: 1)\n"
			<< "  --splitsNum <n>   Maximum cluster fan-out before inserting clusterroute nodes (default: 4)\n"
			<< "  --averageInst <n> Target original instructions per initial cluster (default: 8; cluster mode only)\n"
			<< "  --threads <n>    MCTS rollout workers: 0=auto, 1=serial, 2-64=parallel\n"
			<< "                     (default: ARIADNE_MCTS_THREADS, otherwise auto)\n"
			<< "  --cluster <0|1>  Select normal mapping (0) or clustered mapping (1)\n"
			<< "                     (default: 0; one executable supports both modes)\n"
			<< "  --route-cost-mode <piecewise|smooth>\n"
			<< "                     HIGHQ routing cost assignment (default: piecewise)\n"
			<< "  --highq-only      Skip LOWQ and start directly with HIGHQ=1\n"
			<< "  --rollout-routing Enable exact routing at every rollout step (default: off)\n"
			<< "  --child-lookahead Prefer actions preserving child domains/capacity (default: off)\n"
			<< "                     Normal mapping, II=1; no additional PE count limit\n"
			<< "  --commit-fallback Try other PEs after a failed real commit (default: off)\n"
			<< "                     Normal mapping, II=1; expansion/rollout unchanged\n"
			<< "  --autoB           Compute conservative reward width for UCT exploration (default: off)\n"
			<< "                     Normal mapping, II=1; serial/parallel, both route cost modes\n"
			<< "  --frontier-guard  Reject real commits leaving an empty remaining frontier domain (default: off)\n"
			<< "                     Requires --commit-fallback, normal mapping, II=1, unit weights\n"
			<< "  --router <0|1>    Route non-neighbour edges through dedicated routers (default: 0)\n"
			<< "  --router-slots N  Router entries per router; power of two > 1 (default: 16)\n"
			<< "  --router-like N   0=12 neighbours, 1=8 neighbours, 2=4 neighbours, wrapping (default: 1)\n"
			<< "  --remainestimate  Check provable gate capacity and score remaining slack (default: off)\n"
			<< "                     Enables frontier-guard + commit-fallback; normal mapping, II=1\n"
			<< "  --backtrack <n>   Retain at most n real-prefix snapshots (default: 0=off)\n"
			<< "                     Enables commit-fallback; normal mapping, II=1, unit weights\n"
			<< "  --stride <n>      Checkpoint every n real commits (default: 1)\n"
			<< "                     With --backtrack >0, n>1 selects stridedback; otherwise inert\n"
			<< "  --help            Show this help\n";
	};

	for (int i = 1; i < argc; ++i) {
		if (std::string(argv[i]) == "--help") {
			print_help();
			return 0;
		}
	}
	if (highq_only_count > 1) {
		std::cerr << "Duplicate option: --highq-only" << std::endl;
		return 1;
	}

	auto parse_integer = [](const std::string& option, const std::string& value, int& result) {
		try {
			std::size_t consumed = 0;
			const int parsed = std::stoi(value, &consumed);
			if (consumed != value.size()) {
				throw std::invalid_argument("trailing characters");
			}
			result = parsed;
			return true;
		}
		catch (const std::exception&) {
			std::cerr << "Invalid integer for " << option << ": " << value << std::endl;
			return false;
		}
	};

	bool has_infile = false;
	auto parse_weight = [](const std::string& option, const std::string& value, double& result) {
		try {
			std::size_t consumed = 0;
			const double parsed = std::stod(value, &consumed);
			if (consumed != value.size() || !std::isfinite(parsed) || parsed < 0)
				throw std::invalid_argument("expected a finite nonnegative number");
			result = parsed;
			return true;
		}
		catch (const std::exception&) {
			std::cerr << "Invalid finite nonnegative weight for " << option << ": " << value << std::endl;
			return false;
		}
	};
	std::set<std::string> seen_options;
	for (int i = 1; i < argc; ++i) {
		const std::string argument = argv[i];
		const std::size_t equals = argument.find('=');
		std::string option = argument.substr(0, equals);
		if (option == "--gama") option = "--GAMA";
		else if (option == "--theta") option = "--THETA";
		else if (option == "--lambda") option = "--LAMBDA";
		else if (option == "--route-barrier-eta") option = "--route_barrier_eta";
		const bool has_inline_value = equals != std::string::npos;

		const bool known_option =
			option == "--infile" ||
			option == "--upper" ||
			option == "--cgra_len" ||
			option == "--max" ||
			option == "--longcut" ||
			option == "--router" || option == "--router-slots" || option == "--router-like" ||
			option == "--GAMA" || option == "--THETA" || option == "--LAMBDA" ||
			option == "--route_barrier_eta" ||
			option == "--sim_num" ||
			option == "--II" ||
			option == "--rangesNum" ||
			option == "--splitsNum" ||
			option == "--averageInst" ||
			option == "--threads" ||
			option == "--cluster" ||
			option == "--rollout-routing" ||
			option == "--child-lookahead" ||
			option == "--commit-fallback" ||
			option == "--autoB" ||
			option == "--frontier-guard" ||
			option == "--remainestimate" ||
			option == "--backtrack" ||
			option == "--stride" ||
			option == "--route-cost-mode";
		if (!known_option) {
			std::cerr << "Unknown option: " << option << ". Use --help for usage." << std::endl;
			return 1;
		}
		if (!seen_options.insert(option).second) {
			std::cerr << "Duplicate option: " << option << std::endl;
			return 1;
		}
		if (option == "--rollout-routing" || option == "--child-lookahead" || option == "--commit-fallback" || option == "--autoB" || option == "--frontier-guard" || option == "--remainestimate") {
			if (has_inline_value) {
				std::cerr << option << " does not take a value" << std::endl;
				return 1;
			}
			if (option == "--rollout-routing") rollout_routing = true;
			else if (option == "--child-lookahead") child_lookahead = true;
			else if (option == "--commit-fallback") commit_fallback = true;
			else if (option == "--autoB") autoB = true;
			else if (option == "--remainestimate") remainestimate = true;
			else frontier_guard = true;
			continue;
		}

		std::string value;
		if (has_inline_value) {
			value = argument.substr(equals + 1);
			if (value.empty()) {
				std::cerr << "Missing value for " << option << std::endl;
				return 1;
			}
		}
		else {
			if (i + 1 >= argc || std::string(argv[i + 1]).rfind("--", 0) == 0) {
				std::cerr << "Missing value for " << option << std::endl;
				return 1;
			}
			value = argv[++i];
		}
		if (value.empty()) {
			std::cerr << "Missing value for " << option << std::endl;
			return 1;
		}

		if (option == "--infile") {
			dotfile = value;
			has_infile = true;
		}
		else if (option == "--upper") {
			if (!parse_integer(option, value, upper)) {
				return 1;
			}
		}
		else if (option == "--cgra_len") {
			if (!parse_integer(option, value, cgra_len)) {
				return 1;
			}
		}
		else if (option == "--max") {
			if (!parse_integer(option, value, maxFanOut)) {
				return 1;
			}
		}
		else if (option == "--router") {
			int enabled;
			if (!parse_integer(option, value, enabled)) return 1;
			if (enabled != 0 && enabled != 1) {
				std::cerr << "--router must be 0 or 1" << std::endl;
				return 1;
			}
			router.enabled = enabled == 1;
		}
		else if (option == "--router-slots") {
			if (!parse_integer(option, value, router.slots)) return 1;
		}
		else if (option == "--router-like") {
			if (!parse_integer(option, value, router.topology)) return 1;
		}
		else if (option == "--longcut") {
			if (!parse_integer(option, value, longcut)) return 1;
		}
		else if (option == "--GAMA") {
			if (!parse_weight(option, value, parameters.gama)) return 1;
		}
		else if (option == "--THETA") {
			if (!parse_weight(option, value, parameters.theta)) return 1;
		}
		else if (option == "--LAMBDA") {
			if (!parse_weight(option, value, parameters.lambda)) return 1;
		}
		else if (option == "--route_barrier_eta") {
			if (!parse_weight(option, value, parameters.route_barrier_eta)) return 1;
		}
		else if (option == "--sim_num") {
			if (!parse_integer(option, value, sim_num)) {
				return 1;
			}
		}
		else if (option == "--backtrack") {
			if (!parse_integer(option, value, backtrack_depth)) return 1;
		}
		else if (option == "--stride") {
			if (!parse_integer(option, value, backtrack_stride)) return 1;
		}
		else if (option == "--II") {
			if (!parse_integer(option, value, II)) {
				return 1;
			}
		}
		else if (option == "--rangesNum") {
			if (!parse_integer(option, value, rangesNum)) {
				return 1;
			}
		}
		else if (option == "--splitsNum") {
			if (!parse_integer(option, value, splitsNum)) {
				return 1;
			}
		}
		else if (option == "--averageInst") {
			if (!parse_integer(option, value, averageInst)) {
				return 1;
			}
		}
		else if (option == "--threads") {
			if (!parse_integer(option, value, mcts_threads)) {
				return 1;
			}
		}
		else if (option == "--cluster") {
			if (!parse_integer(option, value, use_cluster)) {
				return 1;
			}
		}
		else if (option == "--route-cost-mode") {
			if (value == "piecewise") {
				route_cost_mode = RouteCostMode::Piecewise;
			}
			else if (value == "smooth") {
				route_cost_mode = RouteCostMode::Smooth;
			}
			else {
				std::cerr
					<< "Invalid value for --route-cost-mode: " << value
					<< ". Expected piecewise or smooth." << std::endl;
				return 1;
			}
		}
	}

	if (argc > 1 && !has_infile) {
		std::cerr << "Missing required option: --infile <file.dot>" << std::endl;
		return 1;
	}
	if (upper <= 0 ||
		cgra_len <= 0 ||
		maxFanOut < 0 ||
		sim_num <= 0 ||
		II <= 0 ||
		rangesNum <= 0 ||
		averageInst <= 0) {
		std::cerr << "--upper, --cgra_len, --sim_num, --II, --rangesNum and --averageInst must all be positive; --max must be nonnegative (0 disables fan-out splitting)" << std::endl;
		return 1;
	}
	if (router.topology < 0 || router.topology > 2) {
		std::cerr << "--router-like must be 0, 1 or 2" << std::endl;
		return 1;
	}
	if (router.slots <= 1 || (router.slots & (router.slots - 1)) != 0) {
		std::cerr << "--router-slots must be a power of two greater than 1" << std::endl;
		return 1;
	}
	if (router.enabled && (use_cluster != 0 || II != 1 || FULLYCONNECT || USEILP)) {
		std::cerr << "--router 1 requires --cluster 0, --II 1 and a mesh MCTS build" << std::endl;
		return 1;
	}
	if (longcut != 0 && longcut != 1) {
		std::cerr << "--longcut must be 0 or 1" << std::endl;
		return 1;
	}
	// Rewards are stored as float, and Dijkstra uses INF as its distance sentinel.
	// Reject finite inputs that would overflow those representations.
	const long double p = cgra_len, c = upper;
	const long double router_entry_bound = route_cost_mode == RouteCostMode::Piecewise ? 4.0L :
		1.0L + parameters.route_barrier_eta * (router.slots-1.0L) * (router.slots-1.0L);
	const long double router_unit_bound = router.slots *
		(1.0L + 0.25L * router.slots + router_entry_bound / router.slots);
	const long double router_bound = router.enabled ? parameters.lambda * router_unit_bound : 0.0L;
	const long double reward_bound = parameters.gama * (p * c) * (p * c)
		+ parameters.theta * p * c * c / 4 + parameters.lambda * c * c + p * c + 1 + router_bound;
	const long double route_bound = p * (1 + 16.0L + parameters.route_barrier_eta * c * c * c);
	if (reward_bound >= std::numeric_limits<float>::max() ||
		(router.enabled && (p * router_unit_bound >= std::numeric_limits<double>::max() ||
			router_entry_bound >= std::numeric_limits<double>::max())) ||
		(route_cost_mode == RouteCostMode::Smooth && route_bound >= INF)) {
		std::cerr << "Weights are too large for this array's reward/routing numeric range" << std::endl;
		return 1;
	}
	if (splitsNum < 2) {
		std::cerr << "--splitsNum must be at least 2" << std::endl;
		return 1;
	}
	const bool threads_configured =
		seen_options.find("--threads") != seen_options.end();
	if (threads_configured &&
		(mcts_threads < 0 ||
		 mcts_threads > static_cast<int>(ariadne::parallel::kMaxRolloutWorkers))) {
		std::cerr
			<< "--threads must be between 0 and 64 "
			<< "(0 selects automatic worker count)" << std::endl;
		return 1;
	}
	if (use_cluster != 0 && use_cluster != 1) {
		std::cerr << "--cluster must be 0 or 1" << std::endl;
		return 1;
	}
	if (use_cluster == 1 && averageInst >= upper) {
		std::cerr << "--averageInst must be smaller than --upper in cluster mode" << std::endl;
		return 1;
	}
	const int cgra_width = static_cast<int>(std::sqrt(static_cast<double>(cgra_len)));
	if (cgra_width * cgra_width != cgra_len) {
		std::cerr << "--cgra_len must be a perfect square for the square CGRA topology" << std::endl;
		return 1;
	}
	if (backtrack_stride < 1) {
		std::cerr << "--stride requires a positive integer" << std::endl;
		return 1;
	}
	if (backtrack_depth < 0 || (backtrack_depth > 0 && (use_cluster != 0 || II != 1))) {
		std::cerr << "--backtrack requires a nonnegative integer, --cluster 0 and --II 1 when enabled" << std::endl;
		return 1;
	}
	if (backtrack_depth > 0) commit_fallback = true;
	if (remainestimate) {
		if (use_cluster != 0 || II != 1) {
			std::cerr << "--remainestimate requires --cluster 0 and --II 1" << std::endl;
			return 1;
		}
		frontier_guard = true;
		commit_fallback = true;
	}
	if (child_lookahead && (use_cluster != 0 || II != 1)) {
		std::cerr << "--child-lookahead requires --cluster 0 and --II 1" << std::endl;
		return 1;
	}
	if (commit_fallback && (use_cluster != 0 || II != 1)) {
		std::cerr << "--commit-fallback requires --cluster 0 and --II 1" << std::endl;
		return 1;
	}
	if (autoB && (use_cluster != 0 || II != 1)) {
		std::cerr << "--autoB requires --cluster 0 and --II 1" << std::endl;
		return 1;
	}
	if (frontier_guard && (use_cluster != 0 || II != 1 || !commit_fallback)) {
		std::cerr << "--frontier-guard requires --commit-fallback, --cluster 0 and --II 1" << std::endl;
		return 1;
	}
	const ariadne::parallel::ParallelMctsOptions mcts_options =
		threads_configured
		? ariadne::parallel::ParallelMctsOptions::from_environment(
			static_cast<std::size_t>(mcts_threads))
		: ariadne::parallel::ParallelMctsOptions::from_environment();
	if (threads_configured) {
		std::cout << "[mapper] MCTS threads=" << mcts_threads
			<< " (CLI; 0=auto)" << std::endl;
	}
	if (router.enabled || seen_options.count("--router") || seen_options.count("--router-like") || seen_options.count("--router-slots"))
		std::cout << "[mapper] router=" << router.enabled << " router-slots=" << router.slots
			<< " router-like=" << router.topology << std::endl;
	std::cout << "[mapper] longcut=" << longcut << " (default: 1)" << std::endl;
	const std::streamsize previous_precision = std::cout.precision();
	std::cout << std::setprecision(17) << "[mapper] GAMA=" << parameters.gama
		<< " THETA=" << parameters.theta << " LAMBDA=" << parameters.lambda
		<< " route_barrier_eta=" << parameters.route_barrier_eta << std::endl;
	std::cout.precision(previous_precision);
	std::cout << "[mapper] rollout-routing=" << (rollout_routing ? 1 : 0)
		<< " (default: 0)" << std::endl;
	std::cout << "[mapper] child-lookahead=" << (child_lookahead ? 1 : 0)
		<< " (default: 0)" << std::endl;
	std::cout << "[mapper] commit-fallback=" << (commit_fallback ? 1 : 0)
		<< " (default: 0)" << std::endl;
	std::cout << "[mapper] autoB=" << (autoB ? 1 : 0)
		<< " (default: 0)" << std::endl;
	std::cout << "[mapper] frontier-guard=" << (frontier_guard ? 1 : 0)
		<< " (default: 0)" << std::endl;
	std::cout << "[mapper] remainestimate=" << (remainestimate ? 1 : 0)
		<< " (default: 0; slack reward weight: 1)" << std::endl;

	std::cout << "[mapper] backtrack=" << backtrack_depth << " (default: 0)" << std::endl;
	std::cout << "[mapper] stride=" << backtrack_stride << " (default: 1)" << std::endl;
	std::cout << "[mapper] backtrack-mode=" << (backtrack_depth == 0 ? "off" :
		(backtrack_stride == 1 ? "backtrack" : "stridedback")) << std::endl;

	int mapper_result = -1;
	if (argc == 1) {
		clock_t s, e;
		s = clock();
		mapper_result = RunMapper(
			dotfile,
			upper,
			cgra_len,
			maxFanOut,
			0,
			sim_num,
			II,
			rangesNum,
			splitsNum,
			averageInst,
			use_cluster == 1,
			mcts_options,
			highq_only,
			route_cost_mode,
			rollout_routing,
			child_lookahead,
			commit_fallback,
			autoB,
			frontier_guard, backtrack_depth, backtrack_stride, remainestimate, longcut, parameters, router);
		e = clock();
		double total_time = double(e - s) / CLOCKS_PER_SEC * 1000;//ms
		std::cout << "totally consumes " << total_time << " ms\n";
	}
	else {
		mapper_result = RunMapper(
			dotfile,
			upper,
			cgra_len,
			maxFanOut,
			0,
			sim_num,
			II,
			rangesNum,
			splitsNum,
			averageInst,
			use_cluster == 1,
			mcts_options,
			highq_only,
			route_cost_mode,
			rollout_routing,
			child_lookahead,
			commit_fallback,
			autoB,
			frontier_guard, backtrack_depth, backtrack_stride, remainestimate, longcut, parameters, router);
	}
	return mapper_result == 1 ? 0 : 1;
}
