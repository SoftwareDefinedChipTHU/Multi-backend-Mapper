#include "../montecarlo.h"

#include <cmath>
#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>

// Preserve the standalone cost test. Integration builds disable these local
// routines and link Env.cpp so that the production routing is checked too.
#ifndef ARIADNE_TEST_REAL_ROUTING
std::vector<int> Env::_find_available_pelist(int route_weight) {
	std::vector<int> available(static_cast<std::size_t>(this->cgra_len), 0);
	if (route_weight > 0 && this->current_node < this->num_nodes) {
		for (int pe = 0; pe < static_cast<int>(this->pe_mapping_list.size()); ++pe) {
			if (this->pe_mapping_list[pe][this->current_II] < this->upper - route_weight) {
				available[pe] = 1;
			}
		}
	}
	return available;
}

RouteResult Env::Dijkstra(
	const std::vector<int>& nodes,
	const std::vector<std::vector<double>>& arcs,
	int source,
	int target) {
	const int node_count = static_cast<int>(nodes.size());
	std::vector<double> distance(static_cast<std::size_t>(node_count), INF);
	std::vector<int> previous(static_cast<std::size_t>(node_count), -1);
	using QueueEntry = std::pair<double, int>;
	std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> queue;

	distance[source] = 0.0;
	queue.push({ 0.0, source });
	while (!queue.empty()) {
		const QueueEntry entry = queue.top();
		queue.pop();
		const double current_distance = entry.first;
		const int current = entry.second;
		if (current_distance != distance[current]) {
			continue;
		}
		if (current == target) {
			break;
		}
		for (int next = 0; next < node_count; ++next) {
			if (arcs[current][next] >= INF) {
				continue;
			}
			const double candidate = current_distance + arcs[current][next];
			if (candidate < distance[next]) {
				distance[next] = candidate;
				previous[next] = current;
				queue.push({ candidate, next });
			}
		}
	}

	std::vector<int> path;
	if (distance[target] < INF) {
		for (int node = target; node != -1; node = previous[node]) {
			path.push_back(node);
			if (node == source) {
				break;
			}
		}
		std::reverse(path.begin(), path.end());
	}
	return { distance[target], path };
}
#endif

namespace {

void require(bool condition, const char* message) {
	if (!condition) {
		throw std::runtime_error(message);
	}
}

void requireNear(double actual, double expected, const char* message) {
	if (std::abs(actual - expected) > 1.0e-9) {
		std::cerr << message << ": expected " << expected << ", got " << actual << '\n';
		throw std::runtime_error(message);
	}
}

Env makeChainEnv(int stored_load, RouteCostMode mode) {
	Env env;
	env.cgra_len = 3;
	env.upper = 16;
	env.current_node = 0;
	env.num_nodes = 1;
	env.current_II = 0;
	env.high_quality = true;
	env.route_cost_mode = mode;
	env.pe_mapping_list = { { -1 }, { stored_load }, { -1 } };
	env.cgra_type.assign(3, std::vector<int>(3, MAXPENALTY));
	env.cgra_type[0][1] = 1;
	env.cgra_type[1][2] = 1;
	return env;
}

void testModeCosts() {
	Env default_mode;
	require(default_mode.route_cost_mode == RouteCostMode::Piecewise,
		"piecewise mode must remain the default");

	Env piecewise_empty = makeChainEnv(-1, RouteCostMode::Piecewise);
	requireNear(piecewise_empty.try_dijkstra(0, 2, 1).distance, 2.0,
		"piecewise cost at an empty intermediate PE");

	Env smooth_empty = makeChainEnv(-1, RouteCostMode::Smooth);
	requireNear(smooth_empty.try_dijkstra(0, 2, 1).distance, 2.062744140625,
		"smooth cost at an empty intermediate PE");

	Env piecewise_loaded = makeChainEnv(7, RouteCostMode::Piecewise);
	requireNear(piecewise_loaded.try_dijkstra(0, 2, 1).distance, 2.5,
		"piecewise cost at a loaded intermediate PE");

	Env smooth_loaded = makeChainEnv(7, RouteCostMode::Smooth);
	requireNear(smooth_loaded.try_dijkstra(0, 2, 1).distance, 4.486328125,
		"smooth cost at a loaded intermediate PE");

	Env smooth_weighted = makeChainEnv(-1, RouteCostMode::Smooth);
	requireNear(smooth_weighted.try_dijkstra(0, 2, 3).distance,
		2.5723396501457726,
		"smooth cost must project the complete route weight");

	smooth_loaded.high_quality = false;
	requireNear(smooth_loaded.try_dijkstra(0, 2, 1).distance, 2.0,
		"LOWQ smooth mode must retain base routing cost");
}

void testModeSelectsPathAndSurvivesCopy() {
	Env env;
	env.cgra_len = 4;
	env.upper = 4;
	env.current_node = 0;
	env.num_nodes = 1;
	env.current_II = 0;
	env.high_quality = true;
	env.pe_mapping_list = { { -1 }, { 1 }, { -1 }, { -1 } };
	env.cgra_type.assign(4, std::vector<int>(4, MAXPENALTY));
	env.cgra_type[0][1] = 1;
	env.cgra_type[1][3] = 1;
	env.cgra_type[0][2] = 3;
	env.cgra_type[2][3] = 1;

	env.route_cost_mode = RouteCostMode::Piecewise;
	const auto piecewise = env.try_dijkstra(0, 3, 1);
	requireNear(piecewise.distance, 3.0, "piecewise selected-path cost");
	require(piecewise.path == std::vector<int>({ 0, 1, 3 }),
		"piecewise mode must use the lower segmented-cost path");

	env.route_cost_mode = RouteCostMode::Smooth;
	const auto smooth = env.try_dijkstra(0, 3, 1);
	requireNear(smooth.distance, 5.015625, "smooth selected-path cost");
	require(smooth.path == std::vector<int>({ 0, 2, 3 }),
		"smooth mode must use the lower projected-load path");

	Env* copy = env.envCopy();
	require(copy->route_cost_mode == RouteCostMode::Smooth,
		"envCopy must preserve route cost mode");
	require(copy->try_dijkstra(0, 3, 1).path == std::vector<int>({ 0, 2, 3 }),
		"copied environment must retain smooth routing behavior");
	delete copy;
}

} // namespace

int main() {
	try {
		testModeCosts();
		testModeSelectsPathAndSurvivesCopy();
		std::cout << "route cost mode regression: PASS\n";
		return 0;
	}
	catch (const std::exception& error) {
		std::cerr << "route cost mode regression: FAIL: " << error.what() << '\n';
		return 1;
	}
}
