#include "../montecarlo.h"

#include <cstdio>
#include <iostream>
#include <vector>

namespace {

bool hasExpectedQuality(const std::vector<std::vector<float>>& quality) {
	return quality.size() == 1 &&
		quality[0].size() == 2 &&
		quality[0][0] == 2.0f &&
		quality[0][1] == 1.0f;
}

} // namespace

int main() {
	TaskNode op0;
	TaskNode op1;
	TaskNode op2;
	TaskNode op3;

	op0.op_num = 0;
	op1.op_num = 1;
	op2.op_num = 2;
	op3.op_num = 3;

	op2.level = 4;
	op2.inner = 1;
	op2.depth = 2;
	op3.level = 4;
	op3.inner = 1;
	op3.depth = 2;

	Env env;
	env.cgra_len = 2;
	env.high_quality = true;
	env.parse_file = "quality_estimate_regression";
	// Deliberately use a non-identity mapping order, as produced by long-edge
	// optimization. Placements remain indexed by TaskNode::op_num.
	env.opnodes_list = { &op2, &op0, &op3, &op1 };
	env.op_mapping_list = {
		{ 0, 0 },
		{ 0, 0 },
		{ 0, 1 },
		{ 0, 1 }
	};

	const std::vector<std::vector<float>> fast = env.qualityEstimateFast();
	const std::vector<std::vector<float>> full = env.qualityEstimate(0);
	std::remove("quality_estimate_regression.II");

	if (!hasExpectedQuality(fast)) {
		std::cerr << "qualityEstimateFast used list position instead of op_num\n";
		return 1;
	}
	if (!hasExpectedQuality(full)) {
		std::cerr << "qualityEstimate used list position instead of op_num\n";
		return 1;
	}
	if (fast != full) {
		std::cerr << "quality estimators disagree\n";
		return 1;
	}

	return 0;
}
