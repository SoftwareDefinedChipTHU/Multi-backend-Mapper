#include "montecarlo.h"
std::vector<std::vector<float>> Env::qualityEstimate(int printout) {
	//get inner pipelining per depth and per level
	//first scan each inner, depth, level pair and get their PE map
	std::vector<std::vector<int>> pairs;
	std::vector<int> t;
	std::vector<std::vector<float>> maxDeep;
	std::vector<int> PENum;
	std::fstream f;
	if (this->high_quality)
		f.open(parse_file + ".II", std::ios::out | std::ios::app);
	else
		f.open(parse_file + "Q.II", std::ios::out | std::ios::app);
	
	for (int i = 0; i < this->opnodes_list.size(); i++) {
		int canF = 0;
		for (int j = 0; j < pairs.size(); j++) {
			if (this->opnodes_list[i]->level == pairs[j][0] && this->opnodes_list[i]->inner == pairs[j][1] && this->opnodes_list[i]->depth == pairs[j][2]) {
				canF = 1;
				break;
			}
		}
		if (canF == 0 && this->opnodes_list[i]->inner == 1) {
			t.clear();
			t.push_back(this->opnodes_list[i]->level);
			t.push_back(1);
			t.push_back(this->opnodes_list[i]->depth);
			pairs.push_back(t);
		}
	}

	for (int i = 0; i < this->addedRoute.size(); i++) {
		int canF = 0;
		for (int j = 0; j < pairs.size(); j++) {
			if (this->addedRoute[i]->level == pairs[j][0] && this->addedRoute[i]->inner == pairs[j][1] && this->addedRoute[i]->depth == pairs[j][2]) {
				canF = 1;
				break;
			}
		}
		if (canF == 0 && this->addedRoute[i]->inner == 1) {
			t.clear();
			t.push_back(this->addedRoute[i]->level);
			t.push_back(1);
			t.push_back(this->addedRoute[i]->depth);
			pairs.push_back(t);
		}
	}
	
	for (int i = 0; i < pairs.size(); i++) {
		PENum.clear();

		for (int j = 0; j < this->cgra_len; j++) {
			PENum.push_back(0);
		}
		for (int k = 0; k < this->opnodes_list.size(); k++) {
			if (this->opnodes_list[k]->level == pairs[i][0] && this->opnodes_list[k]->inner == pairs[i][1] && this->opnodes_list[k]->depth == pairs[i][2]) {
				const int op_num = this->opnodes_list[k]->op_num;
				if(this->op_mapping_list[op_num][1]!=-1)
				PENum[this->op_mapping_list[op_num][1]]++;
			}
		}
		for (int k = 0; k < this->addedRoute.size(); k++) {
			if (this->addedRoute[k]->level == pairs[i][0] && this->addedRoute[k]->inner == pairs[i][1] && this->addedRoute[k]->depth == pairs[i][2]) {
				if (this->route_mapping_list[k][1] != -1)
					PENum[this->route_mapping_list[k][1]]++;
			}
		}
		int max = 0;
		float ave = 0;
		for (int j = 0; j < this->cgra_len; j++) {
			if (PENum[j] > max) {
				max = PENum[j];
			}
			ave += PENum[j];
		}
		ave = ave / this->cgra_len;
		float overall = 0;
		for (int j = 0; j < this->cgra_len; j++) {
			overall = overall + (PENum[j] - ave) * (PENum[j] - ave);
		}
		overall = overall / this->cgra_len;
		if (printout) {
			std::cout << "loops at level " << pairs[i][0] << " with depth " << pairs[i][2] << " have a distribute with max depth "<< max <<": \n";
			for (int j = 0; j < this->cgra_len; j++) {
				std::cout << PENum[j] << " ";
			}
			std::cout << "\n";
			
			f<< "loops at level " << pairs[i][0] << " with depth " << pairs[i][2] << " have a distribute with max depth " << max << " with routing node " << this->addedRoute.size() << ": \n";
			for (int j = 0; j < this->cgra_len; j++) {
				f << PENum[j] << " ";
			}
			f << "\n";
			
		}
		std::vector<float> mypairs;
		mypairs.push_back(max);
		mypairs.push_back(overall);
		maxDeep.push_back(mypairs);
	}
	f.close();
	return maxDeep;
}

std::vector<std::vector<float>> Env::qualityEstimateFast() {
	//get inner pipelining per depth and per level
	//first scan each inner, depth, level pair and get their PE map
	std::vector<std::vector<int>> pairs;
	std::vector<int> t;
	std::vector<std::vector<float>> maxDeep;
	std::vector<int> PENum;
	/*std::fstream f;*/
	

	for (int i = 0; i < this->opnodes_list.size(); i++) {
		int canF = 0;
		for (int j = 0; j < pairs.size(); j++) {
			if (this->opnodes_list[i]->level == pairs[j][0] && this->opnodes_list[i]->inner == pairs[j][1] && this->opnodes_list[i]->depth == pairs[j][2]) {
				canF = 1;
				break;
			}
		}
		if (canF == 0 && this->opnodes_list[i]->inner == 1) {
			t.clear();
			t.push_back(this->opnodes_list[i]->level);
			t.push_back(1);
			t.push_back(this->opnodes_list[i]->depth);
			pairs.push_back(t);
		}
	}

	for (int i = 0; i < this->addedRoute.size(); i++) {
		int canF = 0;
		for (int j = 0; j < pairs.size(); j++) {
			if (this->addedRoute[i]->level == pairs[j][0] && this->addedRoute[i]->inner == pairs[j][1] && this->addedRoute[i]->depth == pairs[j][2]) {
				canF = 1;
				break;
			}
		}
		if (canF == 0 && this->addedRoute[i]->inner == 1) {
			t.clear();
			t.push_back(this->addedRoute[i]->level);
			t.push_back(1);
			t.push_back(this->addedRoute[i]->depth);
			pairs.push_back(t);
		}
	}

	for (int i = 0; i < pairs.size(); i++) {
		PENum.clear();

		for (int j = 0; j < this->cgra_len; j++) {
			PENum.push_back(0);
		}
		for (int k = 0; k < this->opnodes_list.size(); k++) {
			if (this->opnodes_list[k]->level == pairs[i][0] && this->opnodes_list[k]->inner == pairs[i][1] && this->opnodes_list[k]->depth == pairs[i][2]) {
				const int op_num = this->opnodes_list[k]->op_num;
				if (this->op_mapping_list[op_num][1] != -1)
					PENum[this->op_mapping_list[op_num][1]]++;
			}
		}
		for (int k = 0; k < this->addedRoute.size(); k++) {
			if (this->addedRoute[k]->level == pairs[i][0] && this->addedRoute[k]->inner == pairs[i][1] && this->addedRoute[k]->depth == pairs[i][2]) {
				if (this->route_mapping_list[k][1] != -1)
					PENum[this->route_mapping_list[k][1]]++;
			}
		}
		int max = 0;
		float ave = 0;
		for (int j = 0; j < this->cgra_len; j++) {
			if (PENum[j] > max) {
				max = PENum[j];
			}
			ave += PENum[j];
		}
		ave = ave / this->cgra_len;
		float overall = 0;
		for (int j = 0; j < this->cgra_len; j++) {
			overall = overall + (PENum[j] - ave) * (PENum[j] - ave);
		}
		overall = overall / this->cgra_len;
		
		std::vector<float> mypairs;
		mypairs.push_back(max);
		mypairs.push_back(overall);
		maxDeep.push_back(mypairs);
	}
	/*f.close();*/
	return maxDeep;
}
