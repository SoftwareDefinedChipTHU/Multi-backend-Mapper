#include "montecarlo.h"

#define USEPYTHON 0
#define USEROUTE 0
#define DEBUGS 0
#ifdef ARIADNE_LEGACY_ILP_RUNTIME
#include "cnf.h"
#define MAXROUTE (ariadne::ilp::legacyMeshRuntime().max_route)
#else
#define MAXROUTE 2
#endif
#define USEPUREC 1

#ifndef ILP
std::vector<std::vector<int>> Utils::parse_dotCNF(std::string parse_file, int maxFanOut, std::vector<std::vector<int>> cgra_type, std::vector<int> lspe, int upper) {
	std::vector<std::vector<int>> s;
	return s;
}
#endif

#ifdef ILP
int checkRoute(std::vector<std::vector<int>> cgra_type, std::vector<int> v, int start, int end) {
	int correctness = 1;
	std::vector<int> c;
	int ss = 0;

	for (int i = 0; i < v.size(); i++) {
		if (v[i] != -1) {
			c.push_back(v[i]);
			if (ss) {
				assert(0);
			}
		}
		else {
			ss = 1;
		}
	}
	int last = c[0];
	for (int i = 1; i < c.size(); i++) {
		if (cgra_type[last][c[i]] != 1) {
			//assert(0);
			correctness = 0;
		}
		last = c[i];
	}
	if (c.front() != start || c.back() != end) {
		correctness = 0;
	}
	return correctness;
}



void dfs(std::vector<std::vector<int>> cgra_type, int pos, int end, std::vector<int> &v, std::vector<int> &stacks, int &top, std::vector<std::vector<int>> &paths)//从pos点开始访问
{
	int i;
	if (DEBUGS && 0) {
		std::cout << "Get pos " << pos << " and end " << end << std::endl;
	}
	
	if (pos == end) {//到达终点
		stacks[top] = pos;
		for (i = top + 1; i < stacks.size(); i++)
			stacks[i] = -1;
		
		paths.push_back(stacks);
		return;
	}
	else if (top >= MAXROUTE) {
		return;
	}
	v[pos] = 1;//标记被访问过 
	stacks[top++] = pos;//经过的路径加入队列
	for (i = 0; i < cgra_type[pos].size(); i++) {
		if (DEBUGS && 0) {
			std::cout << "Scan child " << i << " at pos " << pos << std::endl;
		}
		if (!v[i] && cgra_type[pos][i] == 1)//如果这个点没有被访问过，而且b与这个点相连，就继续搜索
			dfs(cgra_type, i, end, v, stacks, top, paths);
	}
	v[pos] = 0;//删除标记 
	top--;//队列里删除b
}


std::vector<std::vector<int>> getAllPath4PE(std::vector<std::vector<int>> cgra_type, int pe0, int pe1) {
	std::vector<std::vector<int>> tmpvec;
	std::vector<int> stacks;
	std::vector<int> v;
	for (int i = 0; i < cgra_type.size(); i++) {
		stacks.push_back(-1);
		v.push_back(0);
	}
	//DFS
	int top = 0;

	dfs(cgra_type, pe0, pe1, v, stacks, top, tmpvec);
	return tmpvec;
}
std::vector<std::vector<int>> getAllPath(std::vector<std::vector<int>> cgra_type) {
	std::vector<std::vector<int>> tmpvec;
	std::vector<std::vector<int>> c;
	std::cout << "getting path\n";
	for (int i = 0; i < cgra_type.size(); i++) {
		for (int j = 0; j < cgra_type[i].size(); j++) {
			if (cgra_type[i][j] == MAXPENALTY) {
				c.clear();
				//now find all the path
				if (DEBUGS)
					std::cout << "Get a route path at " << i << " " << j << std::endl;
				c = getAllPath4PE(cgra_type, i, j);
				if (c.size() != 0) {
					if (DEBUGS)
					std::cout << "Get a route path at " << i << " " << j << " with size " << c.size() << std::endl;
				}
				else {
					
					std::cout << "at " << i << " " << j << " Why zero\n";
					if (MAXROUTE >= 3) {
						//assert(0);
					}
					
				}
				if (c.size() != 0) {
					for (int k = 0; k < c.size(); k++) {
						if (checkRoute(cgra_type, c[k], i, j) == 0) {
							assert(0);
						}
						tmpvec.push_back(c[k]);
					}
				}
			}
		}
	}

	return tmpvec;
}

std::vector<std::vector<int>> Utils::parse_dotCNF(std::string parse_file, int maxFanOut, std::vector<std::vector<int>> cgra_type, std::vector<int> lspe, int upper) {
	std::vector<TaskNode*> tasks;
	std::vector<std::vector<int>> mytask;
	std::ifstream fs(parse_file);
	std::vector<int> oriop; std::vector<int> immop; std::vector<int> finalop;
	if (fs.is_open() == 0) {
		std::cout << "Cannot Open File " << parse_file << std::endl;
		return mytask;
	}
	//read the file
	std::string s;
	std::regex pattern0("([a-zA-Z]+)(\\d+)\\[opcode=[a-zA-Z]+\\].*\\[level=(\\d+)\\]");
	std::smatch matches0;
	std::regex pattern1("([a-zA-Z]+)(\\d+)\\s*->\\s*([a-zA-Z]+)(\\d+)\\[operand=(\\d+)\\]");
	std::smatch matches1;
	std::string myType;
	std::string myNum;
	std::vector<std::string> taskstr;
	std::vector<int> taskint;
	std::vector<int> opnum;

	std::vector<int> edgeSrc;
	std::vector<int> edgeDst;

	oriop.clear();
	immop.clear();

	std::vector<int> levels;
	std::vector<int> inners;
	std::vector<int> depths;
	std::vector<std::vector<int>> canParallels;
	std::vector<int> tParallel;

	while (std::getline(fs, s))	//1024是单次读取的最大字符数量
	{
		if (std::regex_search(s, matches0, pattern0)) {//search is a node
			myType.clear();
			int i = 0;
			while (i < s.size()) {
				if (s[i] >= 48 && s[i] <= 57) {
					break;
				}
				myType = myType + s[i];
				i++;
			}
			myNum.clear();
			while (i < s.size()) {
				if (s[i] == '[') {
					break;
				}
				myNum = myNum + s[i];
				i++;
			}

			//get level,inner,depth if exist
			int mk = 0;
			int haveLevel = 0;
			for (mk = 0; mk < s.size() - 5; mk++) {
				if (s.substr(mk, 5) == "level") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				while (u < s.size()) {
					if (s[u] == ']') {
						break;
					}
					level = level + s[u];
					u++;
				}
				levels.push_back(std::stoi(level));
			}
			else {
				levels.push_back(0);
			}
			mk = 0;
			haveLevel = 0;
			for (mk = 0; mk < s.size() - 5; mk++) {
				if (s.substr(mk, 5) == "inner") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				while (u < s.size()) {
					if (s[u] == ']') {
						break;
					}
					level = level + s[u];
					u++;
				}
				inners.push_back(std::stoi(level));
			}
			else {
				inners.push_back(0);
			}

			mk = 0;
			haveLevel = 0;
			for (mk = 0; mk < s.size() - 5; mk++) {
				if (s.substr(mk, 5) == "depth") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				while (u < s.size()) {
					if (s[u] == ']') {
						break;
					}
					level = level + s[u];
					u++;
				}
				depths.push_back(std::stoi(level));
			}
			else {
				depths.push_back(0);
			}

			mk = 0;
			haveLevel = 0;
			for (mk = 0; mk < s.size() - 11; mk++) {
				if (s.substr(mk, 11) == "canParallel") {
					haveLevel = 1;
					break;
				}
			}
			if (haveLevel) {
				int u = 0;
				for (u = mk; u < s.size(); u++) {
					if (s[u] >= 48 && s[u] <= 57) {
						break;
					}
				}
				std::string level;
				level.clear();
				tParallel.clear();
				while (u < s.size() && s[u] != ']') {
					level.clear();
					while (u < s.size()) {
						if (s[u] == ',' || s[u] == ']') {
							break;
						}
						level = level + s[u];
						if (level != "null")
							tParallel.push_back(std::stoi(level));
						u++;
					}
					while (u < s.size() && (s[u] == ',' || s[u] == ' ')) {
						u++;
					}
				}
				canParallels.push_back(tParallel);
			}
			else {
				tParallel.clear();
				canParallels.push_back(tParallel);
			}
			if (this->dic_task_ch.find(myType) == this->dic_task_ch.end()) {
				std::cout << "Wrong type " << myType << std::endl;
			}
			assert(this->dic_task_ch.find(myType) != this->dic_task_ch.end());
			taskint.push_back(this->dic_task_ch[myType]);
			opnum.push_back(std::stoi(myNum));
		}
		if (std::regex_search(s, matches1, pattern1)) {//search is a edge
			int i = 0;
			myType.clear();

			while (i < s.size()) {
				if (s[i] >= 48 && s[i] <= 57) {
					break;
				}
				myType = myType + s[i];
				i++;
			}
			myNum.clear();
			while (i < s.size()) {
				if (s[i] == '-') {
					break;
				}
				myNum = myNum + s[i];
				i++;
			}
			assert(this->dic_task_ch.find(myType) != this->dic_task_ch.end());

			edgeSrc.push_back(std::stoi(myNum));

			myType.clear();

			while (i < s.size()) {
				if (s[i] >= 48 && s[i] <= 57) {
					break;
				}
				myType = myType + s[i];
				i++;
			}
			myNum.clear();
			while (i < s.size()) {
				if (s[i] == '-') {
					break;
				}
				myNum = myNum + s[i];
				i++;
			}
			//assert(dic_task_ch.find(myType) != dic_task_ch.end());

			edgeDst.push_back(std::stoi(myNum));
		}
	}
	//all is good
	//if (DEBU) {
		/*std::ofstream of("edges.txt");

		of << "Get edges: [";
		for (int m = 0; m < edgeSrc.size(); m++) {
			of << "(" << edgeSrc[m] << ", " << edgeDst[m] << ")\n ";
		}
		of << "];\n";*/

		//}
	std::cout << "Get edges: [";
	for (int m = 0; m < edgeSrc.size(); m++) {
		std::cout << "(" << edgeSrc[m] << ", " << edgeDst[m] << ") ";
	}
	std::cout << "];\n";
	std::cout << "Get tasks: [";
	for (int m = 0; m < taskint.size(); m++) {
		std::cout << taskint[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get OpNum: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << opnum[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Levels: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << levels[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get inners: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << inners[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get depths: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << depths[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Parallel: [";
	for (int m = 0; m < opnum.size(); m++) {
		std::cout << "(";
		for (int ny = 0; ny < canParallels[m].size(); ny++)
			std::cout << canParallels[m][ny] << " ";
		std::cout << ")";
	}
	std::cout << "];\n";
	//now eliminate the const
	std::vector<int> tmpTask;
	std::vector<int> tmpNum;
	std::vector<int> tmpSrc;
	std::vector<int> tmpDst;
	std::vector<int> toRemove;

	std::vector<int> tmplevels;
	std::vector<int> tmpinners;
	std::vector<int> tmpdepths;
	std::vector<std::vector<int>> tmpcanParallels;
	for (int i = 0; i < taskint.size(); i++) {
		if (taskint[i] == 0) {
			//const to remove, const can only be src
			toRemove.push_back(opnum[i]);
			//of << "\ntoremove" << opnum[i] << "\n";
		}
		else {
			tmpTask.push_back(taskint[i]);
			tmplevels.push_back(levels[i]);
			tmpinners.push_back(inners[i]);
			tmpdepths.push_back(depths[i]);
			tmpcanParallels.push_back(canParallels[i]);
			tmpNum.push_back(opnum[i]);
		}
	}
	for (int i = 0; i < edgeSrc.size(); i++) {
		int findk = 0;
		for (int j = 0; j < toRemove.size(); j++) {
			if (toRemove[j] == edgeSrc[i]) {
				findk = 1;
				break;
			}
		}
		if (!findk) {
			tmpSrc.push_back(edgeSrc[i]);
			tmpDst.push_back(edgeDst[i]);
		}
	}
	/*of << "Get after edges: [";
	for (int m = 0; m < tmpDst.size(); m++) {
		of << "(" << tmpSrc[m] << ", " << tmpDst[m] << ")\n ";
	}
	of << "];\n";*/
	std::cout << "Get Non-const tasks: [";
	for (int m = 0; m < tmpTask.size(); m++) {
		std::cout << tmpTask[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const OpNum: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmpNum[m] << " ";
	}
	std::cout << "];\n";

	std::cout << "Get Non-const Levels: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmplevels[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const inners: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmpinners[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const depths: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << tmpdepths[m] << " ";
	}
	std::cout << "];\n";
	std::cout << "Get Non-const Parallel: [";
	for (int m = 0; m < tmpNum.size(); m++) {
		std::cout << "(";
		for (int ny = 0; ny < tmpcanParallels[m].size(); ny++)
			std::cout << tmpcanParallels[m][ny] << " ";
		std::cout << ")";
	}
	std::cout << "];\n";
	//now should reduce fanout
	oriop = tmpNum;
	this->reduceFanOut(tmpTask, tmpNum, tmpSrc, tmpDst, tmplevels, tmpinners, tmpdepths, tmpcanParallels, maxFanOut);
	immop = tmpNum;
	//finally get the tasks
	int min = tmpNum[0];
	/*of << "Get final edges: [";
	for (int m = 0; m < tmpDst.size(); m++) {
		of << "(" << tmpSrc[m] << ", " << tmpDst[m] << ")\n ";
	}
	of << "];\n";*/

	for (int k = 0; k < tmpNum.size(); k++) {
		if (tmpNum[k] < min) {
			min = tmpNum[k];

		}
		/*if (k == 200) {
			of << "200 at " << tmpNum[k] << std::endl;
		}
		if (tmpNum[k] == 263) {
			of << "TmpNUM 263 at " << k << std::endl;
		}
		if (tmpNum[k] == 279) {
			of << "TmpNUM 279 at " << k << std::endl;
		}*/
	}
	finalop.clear();
	for (int k = 0; k < tmpNum.size(); k++) {
		finalop.push_back(k);
	}
	std::vector<int> finalSrcs;
	std::vector<int> finalDsts;

	for (int k = 0; k < tmpSrc.size(); k++) {
		int findk = 0;
		int mmk = 0;
		for (int m = 0; m < tmpNum.size(); m++) {
			if (tmpNum[m] == tmpSrc[k]) {
				findk = 1;
				mmk = m;
				break;
			}
		}
		assert(findk == 1);
		finalSrcs.push_back(finalop[mmk]);
		findk = 0;
		for (int m = 0; m < tmpNum.size(); m++) {
			if (tmpNum[m] == tmpDst[k]) {
				findk = 1;
				mmk = m;
				break;
			}
		}
		assert(findk == 1);
		finalDsts.push_back(finalop[mmk]);

	}
	std::vector<int> haveSeen0;
	std::vector<int> haveSeen1;
	int Isee = 0;
	for (int i = 0; i < finalSrcs.size(); i++) {
		Isee = 0;
		for (int j = 0; j < haveSeen0.size(); j++) {
			if (haveSeen0[j] == finalSrcs[i] && haveSeen1[j] == finalDsts[i]) {
				Isee = 1;
			}
		}
		if (Isee == 0) {
			haveSeen0.push_back(finalSrcs[i]);
			haveSeen1.push_back(finalDsts[i]);
		}
	}
	//append tasks
	for (int k = 0; k < finalop.size(); k++) {
		TaskNode* t = new TaskNode();
		t->op_num = finalop[k];
		t->name = t->op_num;
		t->node_type = tmpTask[k];
		//make child
		t->total_unique_edges = haveSeen0.size();
		t->level = tmplevels[k];
		t->inner = tmpinners[k];
		t->depth = tmpdepths[k];
		t->canParallel = tmpcanParallels[k];
		t->clusterWeight = 1;
		tasks.push_back(t);
	}
	for (int k = 0; k < finalop.size(); k++) {

		//make child
		for (int m = 0; m < finalSrcs.size(); m++) {
			if (finalSrcs[m] == tasks[k]->op_num) {
				int fk = 0;
				int num = 0;
				for (int n = 0; n < finalop.size(); n++) {
					if (finalop[n] == finalDsts[m]) {
						fk = 1;
						num = n;
						break;
					}
				}
				assert(fk == 1);
				tasks[k]->child_nodes.push_back(tasks[num]);
			}
		}
		//tasks.push_back(t);

		//make parent
		for (int m = 0; m < finalDsts.size(); m++) {
			if (finalDsts[m] == tasks[k]->op_num) {
				int fk = 0;
				int num = 0;
				for (int n = 0; n < finalop.size(); n++) {
					if (finalop[n] == finalSrcs[m]) {
						fk = 1;
						num = n;
						break;
					}
				}
				assert(fk == 1);
				tasks[k]->parent_nodes.push_back(tasks[num]);
			}
		}
	}
	/*of << "Get ordered edges: [";
	for (int m = 0; m < finalSrcs.size(); m++) {
		of << "(" << finalSrcs[m] << ", " << finalDsts[m] << ")\n ";
	}
	of << "];\n";*/
	fs.close();
	//now generating the LP file to use ILP
	//first define the map variables, variable is which inst at which pe, e.g., inst0 at pe0 is 0, inst0 at pe1 is 1
	//second define the edge variable, this is whch edge is at which pe edges, e.g., x0 is edge0 at pe0-pe0, x1 is edge0 at pe0-pe1
	//write constraint 0, each inst is only mapped to one pe, that is v0+v1+v2...=1
	//constraint 1, each pe possesses inst num no more than upper v0+vcgraSize+...<=upper
	//constraint 2, each edge is properly mapped, src and dest constraint: for each edge x0-v0=0, x0-vcgraSize=0
	//constraint 3, each edge should be mapped once: x0+x1+...=1
	//constraint 4, each load/store node should be at certain PE, that is for load store only some of the variable can be 1
	if (USEPUREC) {
		try {
			GRBEnv env = GRBEnv(true);
			env.set("LogFile", "mip1.log");
			env.start();

			GRBModel model = GRBModel(env);
			#ifdef ARIADNE_LEGACY_ILP_RUNTIME
            model.set(GRB_DoubleParam_TimeLimit, ariadne::ilp::legacyMeshRuntime().time_limit_seconds);
            model.set(GRB_IntParam_Threads, ariadne::ilp::legacyMeshRuntime().threads);
#else
            model.set(GRB_DoubleParam_TimeLimit, 1800);
#endif
			//model.set(GRB_IntParam_Threads, 12);
			int fans = 0;
			int i = 0;
			for (i = 0; i < cgra_type[0].size(); i++) {
				if (cgra_type[0][i] == 1) {
					fans++;
				}
			}

			std::cout << "fans: " << fans << std::endl;
			std::vector<std::vector<int>> routedPath;
			std::cout << "now get all path\n";
			routedPath = getAllPath(cgra_type);
			// Create variables
			GRBVar* x = new GRBVar[finalop.size() * cgra_type.size()];
			GRBVar* y = new GRBVar[finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size())];
			GRBVar* z = new GRBVar[finalop.size() * cgra_type.size()];
			x = model.addVars(finalop.size() * cgra_type.size(), GRB_BINARY);
			z = model.addVars(finalop.size() * cgra_type.size(), GRB_BINARY);
			y = model.addVars(finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()), GRB_BINARY);
			std::string VarName;
			int average = finalop.size() / cgra_type.size();
			// Set objective
			GRBQuadExpr obj = 0.0;
			for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
				obj += x[i];
			}
			if (MAXROUTE >= 3 || 1) {
				for (int i = 0; i < cgra_type.size(); i++) {
					for (int j = 0; j < finalop.size(); j++) {
						//obj += (x[i + j * cgra_type.size()] - average) * (x[i + j * cgra_type.size()] - average);


					}
				}
				/*for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
					obj -= z[i];
				}*/
			}
			for (i = 0; i < finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()); i++) {
				obj += y[i];
			}
			model.setObjective(obj,GRB_MAXIMIZE);

			// Add constraint 0
			std::cout << "dumping the constraint 0\n";
			for (i = 0; i < finalop.size(); i++) {
				if (tasks[i]->node_type != dic_task_ch["loadi"] && tasks[i]->node_type != dic_task_ch["storei"]) {
					GRBLinExpr exp0 = 0.0;
					for (int j = 0; j < cgra_type.size(); j++) {
						exp0 += x[i * cgra_type.size() + j];
					}
					model.addConstr(exp0 == 1);
				}
				else {
					GRBLinExpr exp0 = 0.0;
					for (int j = 0; j < cgra_type.size(); j++) {
						exp0 += x[i * cgra_type.size() + j];
					}
					model.addConstr(exp0 == 1);
					for (int j = 0; j < lspe.size(); j++) {
						if (lspe[j] == 0) {
							GRBLinExpr exp1 = 0.0;
							exp1 += x[i * cgra_type.size() + j];
							model.addConstr(exp1 == 0);
						}
					}
				}
			}

			//Add constraint 1
			std::cout << "dumping the constraint 1\n";
			for (i = 0; i < cgra_type.size(); i++) {
				GRBLinExpr exp0 = 0.0;
				for (int j = 0; j < finalop.size(); j++) {
					exp0 += x[i + j * cgra_type.size()];
					if (MAXROUTE >= 1) {
						exp0 += z[i + j * cgra_type.size()];
					}
				}
				model.addConstr(exp0 <= upper);
			}
			
			//Add constraint 2
			std::cout << "Route path is " << routedPath.size() << std::endl;
			std::cout << "total cgra path are " << ((fans)*cgra_type.size() + routedPath.size()) << " with original inst edges " << finalSrcs.size() << std::endl;
			std::cout << "dumping the constraint 2\n";
			for (i = 0; i < finalSrcs.size(); i++) {
				for (int j = 0; j < ((fans)*cgra_type.size()); j++) {
					int k = 0;
					int src = 0;
					int dest = 0;
					int corresponding = 0;
					int myfals = 0;
					for (int m = 0; m < cgra_type.size(); m++) {
						for (int n = 0; n < cgra_type[m].size(); n++) {
							if (k == j && cgra_type[m][n] == 1) {
								dest = n;
								myfals = 1;
								break;
							}
							else {
								if (1 && cgra_type[m][n] == 1)
									k++;
							}
						}
						if (myfals) {
							src = m;
							break;
						}
					}
					int flags = 0;
					for (int m = 0; m < cgra_type.size(); m++) {
						for (int n = 0; n < cgra_type[m].size(); n++) {
							if (n == src && m == dest) {
								flags = 1;
								break;
							}
							else {
								if (1 && cgra_type[m][n] == 1)
									corresponding++;
							}
						}
						if (flags == 1) {
							//src = m;
							break;
						}
					}
					int actsrc = finalSrcs[i];
					int actdest = finalDsts[i];
					if (corresponding != j) {
						if (actsrc * cgra_type.size() + src == actdest * cgra_type.size() + dest && actsrc != actdest) {

							assert(0);
						}
						else if (actsrc != actdest) {
							GRBLinExpr exp0 = 0.0;
							exp0 += x[actsrc * cgra_type.size() + src];
							exp0 += x[actdest * cgra_type.size() + dest];
							exp0 -= (2 * y[i * ((fans)*cgra_type.size() + routedPath.size()) + j]);
							model.addConstr(exp0 >= 0);
							model.addConstr(exp0 <= 1);
							assert(dest != src);
						}
						else {
							if (src == dest) {
								assert(0);
							}
							else {
								GRBLinExpr exp0 = 0.0;
								exp0 += (y[i * ((fans)*cgra_type.size() + routedPath.size()) + j]);
								model.addConstr(exp0 == 0);
							}
						}
						
					}
					else {
						if (actsrc * cgra_type.size() + src == actdest * cgra_type.size() + dest && actsrc != actdest) {
							assert(0);
						}
						else if (actsrc != actdest) {
							GRBLinExpr exp0 = 0.0;
							exp0 += x[actsrc * cgra_type.size() + src];
							exp0 += x[actdest * cgra_type.size() + dest];
							exp0 -= (2 * y[i * ((fans)*cgra_type.size() + routedPath.size()) + j]);
							model.addConstr(exp0 >= 0);
							model.addConstr(exp0 <= 1);
							assert(dest == src);
						}
						else {
							if (src == dest) {
								GRBLinExpr exp0 = 0.0;
								exp0 += 2 * x[actsrc * cgra_type.size() + src];
								exp0 -= (2 * y[i * ((fans)*cgra_type.size() + routedPath.size()) + j]);
								model.addConstr(exp0 == 0);
								
							}
							else {
								assert(0);
							}
						}
					}

				}

			}
			std::cout << "dumping the routed\n";
			//routed path constraint
			for (i = 0; i < finalSrcs.size(); i++) {

				for (int j = ((fans)*cgra_type.size()); j < ((fans)*cgra_type.size() + routedPath.size()); j++) {
					GRBLinExpr exp0 = 0.0;
					std::vector<int> tmp;
					tmp.clear();
					int flagss = 0;
					for (int m = 0; m < routedPath[j - ((fans)*cgra_type.size())].size(); m++) {
						if (routedPath[j - ((fans)*cgra_type.size())][m] != -1) {
							tmp.push_back(routedPath[j - ((fans)*cgra_type.size())][m]);
							if (flagss) {
								assert(0);
							}
						}
						else {
							flagss = 1;
						}
					}
					if (tmp.size() <= 2) {
						std::cout << "Path is " << tmp.size() << " " << tmp.front() << " " << tmp.back() << std::endl;
					}
					assert(tmp.size() > 2);
					exp0 += x[finalSrcs[i] * cgra_type.size() + tmp.front()];
					exp0 += x[finalDsts[i] * cgra_type.size() + tmp.back()];
					
					for (int m = 1; m < tmp.size() - 1; m++) {
						exp0 += z[finalSrcs[i] * cgra_type.size() + tmp[m]];
					}
					exp0 -= (tmp.size() * y[i * ((fans)*cgra_type.size() + routedPath.size()) + j]);
					model.addConstr(exp0 >= 0);
					model.addConstr(exp0 <= tmp.size() - 1);
					
				}
			}
			std::cout << "dumping the constraint 3\n";
			//Add constraint 3
			for (i = 0; i < finalSrcs.size(); i++) {
				GRBLinExpr exp0 = 0.0;
				for (int j = 0; j < ((fans)*cgra_type.size() + routedPath.size()); j++) {
					exp0 += y[i * ((fans)*cgra_type.size() + routedPath.size()) + j];
					
					
				}
				model.addConstr(exp0 == 1);
			}


			// Optimize model
			std::cout << "Opt start\n";
			model.optimize();
#ifdef ARIADNE_LEGACY_ILP_RUNTIME
            auto& runtime = ariadne::ilp::legacyMeshRuntime();
            runtime.solver_status = model.get(GRB_IntAttr_Status);
            runtime.solution_count = model.get(GRB_IntAttr_SolCount);
            if (runtime.solution_count == 0) return mytask;
#endif
			std::cout << "Opt over\n";
			
			std::ofstream fsnew(parse_file + ".ilp.txt");
			for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
				fsnew << "x[" << i << "]=" << x[i].get(GRB_DoubleAttr_X) << std::endl;
			}
			for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
				fsnew << "z[" << i << "]=" << z[i].get(GRB_DoubleAttr_X) << std::endl;
			}
			for (i = 0; i < finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()); i++) {
				fsnew << "y[" << i << "]=" << y[i].get(GRB_DoubleAttr_X) << std::endl;
			}
			fsnew.close();
			std::cout << "Obj: " << model.get(GRB_DoubleAttr_ObjVal) << std::endl;

			//dump mapping
			std::ofstream of(parse_file + ".ilp.map");
			if (of.is_open() == 0) {
				std::cout << "cannot open " << parse_file + ".ilp.map" << std::endl;
				return mytask;
			}
			of << "Dumping mapping results!\n";

			of << "placement results!\n";
			of << "[";
			for (int i = 0; i < finalop.size(); i++) {
				of << "[ 0 ";
				int seen1 = 0;
				int d = 0;
				for (int kc = 0; kc < cgra_type.size(); kc++) {
					if (x[i * cgra_type.size() + kc].get(GRB_DoubleAttr_X) == 1) {
						if (seen1 == 1) {
							assert(0);
						}
						d = kc;
						seen1 = 1;
					}
				}
				of << d;
				of << "]";
				if (i == finalop.size() - 1) {
					of << "]\n";
				}
				else {
					of << "\n";
				}
			}
			std::vector<int> instNum;
			std::vector<int> instNums;
			for (int kkk = 0; kkk < cgra_type.size(); kkk++) {
				instNum.push_back(0);
				instNums.push_back(0);
			}
			for (int i = 0; i < finalop.size(); i++) {

				for (int kc = 0; kc < cgra_type.size(); kc++) {
					if (x[i * cgra_type.size() + kc].get(GRB_DoubleAttr_X) == 1) {
						
						instNum[kc]++;
						instNums[kc]++;
					}
				}
			}
			for (int i = 0; i < finalop.size(); i++) {

				for (int kc = 0; kc < cgra_type.size(); kc++) {
					if (z[i * cgra_type.size() + kc].get(GRB_DoubleAttr_X) == 1) {

						instNum[kc]++;
					}
				}
			}
			int fkd = 0;
			for (int kkk = 0; kkk < cgra_type.size(); kkk++) {
				if (instNum[kkk] > upper) {
					std::cout << "exceed upper " << instNum[kkk] << " upper is " << upper << std::endl;
					fkd = 1;
				}
				//std::cout << " upper " << instNum[kkk] << " upper is " << upper << std::endl;
			}
			
			assert(fkd == 0);
			of << "original ops!\n";
			of << "[";
			for (int i = 0; i < oriop.size(); i++) {
				of << " " << oriop[i];
			}
			of << "]\n";

			of << "fanout reduced ops!\n";
			of << "[";
			for (int i = 0; i < immop.size(); i++) {
				of << " " << immop[i];
			}
			of << "]\n";

			of << "final processing ops!\n";
			of << "[";
			for (int i = 0; i < finalop.size(); i++) {
				of << " " << finalop[i];
			}
			of << "]\n";

			of << "connections!\n";
			of << "[";
			for (int i = 0; i < finalSrcs.size(); i++) {
				of << "[" << finalSrcs[i] << ", " << finalDsts[i] << "]";
				if (i == finalSrcs.size() - 1) {
					of << "]\n";
				}
				else {
					of << ", ";
				}
			}

			of << "connection paths!\n";
			of << "[";
			std::vector<std::vector<int>> seenPath;
			std::vector<int> mykkt;
			std::vector<std::vector<int>> mykkt1;
			for (int i = 0; i < finalSrcs.size(); i++) {
				mykkt1.push_back(mykkt);
			}
			for (int i = 0; i < finalop.size(); i++) {
				seenPath.push_back(mykkt);
			}
			for (int i = 0; i < finalSrcs.size(); i++) {
				of << "[";
				int seens = 0;
				for (int kc = 0; kc < ((fans)*cgra_type.size()); kc++) {
					if (y[i * ((fans)*cgra_type.size() + routedPath.size()) + kc].get(GRB_DoubleAttr_X) == 1) {
						assert(seens == 0);
						seens = 1;
						int src = 0;
						int dest = 0;
						int corresponding = 0;
						int myfals = 0;
						int k = 0;
						for (int m = 0; m < cgra_type.size(); m++) {
							for (int n = 0; n < cgra_type[m].size(); n++) {
								if (k == kc && cgra_type[m][n] == 1) {
									dest = n;
									myfals = 1;
									break;
								}
								else {
									if (1 && cgra_type[m][n] == 1)
										k++;
								}
							}
							if (myfals) {
								src = m;
								break;
							}
						}
						of << src << ", " << dest;
						
							
						int seen1 = 0;
						int d = 0;
						for (int kcs = 0; kcs < cgra_type.size(); kcs++) {
							if (x[finalSrcs[i] * cgra_type.size() + kcs].get(GRB_DoubleAttr_X) == 1) {
								if (seen1 == 1) {
									assert(0);
								}
								d = kcs;
								seen1 = 1;
							}
						}
						assert(src == d);
						seen1 = 0;
						d = 0;
						for (int kcs = 0; kcs < cgra_type.size(); kcs++) {
							if (x[finalDsts[i] * cgra_type.size() + kcs].get(GRB_DoubleAttr_X) == 1) {
								if (seen1 == 1) {
									assert(0);
								}
								d = kcs;
								seen1 = 1;
							}
						}
						assert(dest == d);
						
					}
				}

				
				for (int kc = 0; kc < (routedPath.size()); kc++) {
					if (y[i * ((fans)*cgra_type.size() + routedPath.size()) + kc + (fans)*cgra_type.size()].get(GRB_DoubleAttr_X) == 1) {



						assert(seens == 0);
						std::vector<int> tmp;
						tmp.clear();
						int flagss = 0;
						for (int m = 0; m < routedPath[kc].size(); m++) {
							if (routedPath[kc][m] != -1) {
								tmp.push_back(routedPath[kc][m]);
								if (flagss) {
									assert(0);
								}
							}
							else {
								flagss = 1;
							}
						}
						if (tmp.size() <= 2) {
							std::cout << "Path is " << tmp.size() << " " << tmp.front() << " " << tmp.back() << std::endl;
						}
						assert(tmp.size() > 2);

						int seen1 = 0;
						int d = 0;
						for (int kcs = 0; kcs < cgra_type.size(); kcs++) {
							if (x[finalSrcs[i] * cgra_type.size() + kcs].get(GRB_DoubleAttr_X) == 1) {
								if (seen1 == 1) {
									assert(0);
								}
								d = kcs;
								seen1 = 1;
							}
						}
						assert(tmp.front() == d);
						seen1 = 0;
						d = 0;
						for (int kcs = 0; kcs < cgra_type.size(); kcs++) {
							if (x[finalDsts[i] * cgra_type.size() + kcs].get(GRB_DoubleAttr_X) == 1) {
								if (seen1 == 1) {
									assert(0);
								}
								d = kcs;
								seen1 = 1;
							}
						}
						assert(tmp.back() == d);

						int nkk = 0;
						for (int m = 0; m < tmp.size() - 1; m++) {
							int fff = 0;
							int fff1 = 0;
							if (m == 0) {
								assert(x[finalSrcs[i] * cgra_type.size() + tmp[m]].get(GRB_DoubleAttr_X) == 1);
							}
							else if (m == tmp.size() - 1) {
								assert(x[finalDsts[i] * cgra_type.size() + tmp[m]].get(GRB_DoubleAttr_X) == 1);
							}
							else {
								assert(z[finalSrcs[i] * cgra_type.size() + tmp[m]].get(GRB_DoubleAttr_X) == 1);
								
							}
							if (m < tmp.size() - 2) {
								for (int mc = 0; mc < seenPath[finalSrcs[i]].size(); mc++) {
									if (seenPath[finalSrcs[i]][mc] == tmp[m]) {
										fff = 1;
										break;
									}
								}
								for (int mc = 0; mc < seenPath[finalSrcs[i]].size(); mc++) {
									if (seenPath[finalSrcs[i]][mc] == tmp[m + 1]) {
										fff1 = 1;
										break;
									}
								}
							}
							else {
								for (int mc = 0; mc < seenPath[finalSrcs[i]].size(); mc++) {
									if (seenPath[finalSrcs[i]][mc] == tmp[m]) {
										fff = 1;
										break;
									}
								}
							}
							if (fff == 1 && fff1 == 0) {
								nkk = m;
								break;
							}
							else if (fff == 0) {
								nkk = m;
								break;
							}
						}
						for (int m = nkk; m < tmp.size(); m++) {
							
							if (m != tmp.size() - 1) {
								of << tmp[m] << ", ";
								seenPath[finalSrcs[i]].push_back(tmp[m]);
							}
							else {
								of << tmp[m];
							}
						}
						
					}
				}
				of << "]";
				if (i == finalSrcs.size() - 1) {
					of << "]\n";
				}
				else {
					of << ", ";
				}
			}
			of << "mapping dumped over!\n";
            of.close();
#ifdef ARIADNE_LEGACY_ILP_RUNTIME
            if (!of || !fsnew) throw std::runtime_error("Failed writing legacy mesh ILP output");
            ariadne::ilp::legacyMeshRuntime().map_written = true;
#endif
			std::cout << "nodes " << finalop.size() << " edges " << finalSrcs.size() << std::endl;
		}
		catch (GRBException e) {
			std::cout << "Error code = " << e.getErrorCode() << std::endl;
			std::cout << e.getMessage() << std::endl;
		}
		catch (...) {
			std::cout << "Exception during optimization" << std::endl;
		}

		
	}
	else if (USEROUTE) {
		//dump a LP file
		std::ofstream fsnew("mapRouted.lp");
		fsnew << "Maximize\n";
		fsnew << "obj: ";
		int i = 0;
		for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
			fsnew << "x" << i << " + ";
		}
		int fans = 0;
		for (i = 0; i < cgra_type[0].size(); i++) {
			if (cgra_type[0][i] == 1) {
				fans++;
			}
		}
		std::cout << "fans: " << fans << std::endl;
		std::vector<std::vector<int>> routedPath;
		std::cout << "now get all path\n";
		routedPath = getAllPath(cgra_type);
		for (i = 0; i < finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()); i++) {
			if (i != finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()) - 1) {
				fsnew << "y" << i << " + ";
			}
			else {
				fsnew << "y" << i << " - ";
			}
		}
		for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
			if (i != finalop.size() * cgra_type.size() - 1) {
				fsnew << "z" << i << " - ";
			}
			else {
				fsnew << "z" << i;
			}
		}
		fsnew << "\nSubject to\n";
		int constraintNum = 0;
		for (i = 0; i < finalop.size(); i++) {
			if (tasks[i]->node_type != dic_task_ch["loadi"] && tasks[i]->node_type != dic_task_ch["storei"]) {
				fsnew << "c" << constraintNum << ": ";
				for (int j = 0; j < cgra_type.size(); j++) {
					if (j != cgra_type.size() - 1) {
						fsnew << "x" << i * cgra_type.size() + j << " + ";
					}
					else {
						fsnew << "x" << i * cgra_type.size() + j << " = 1";
					}
				}
				fsnew << std::endl;
			}
			else {
				fsnew << "c" << constraintNum << ": ";
				for (int j = 0; j < cgra_type.size(); j++) {
					if (j != cgra_type.size() - 1) {
						fsnew << "x" << i * cgra_type.size() + j << " + ";
					}
					else {
						fsnew << "x" << i * cgra_type.size() + j << " = 1";
					}
				}
				fsnew << std::endl;

				for (int j = 0; j < lspe.size(); j++) {
					if (lspe[j] == 0) {
						constraintNum++;
						fsnew << "c" << constraintNum << ": ";
						fsnew << "x" << i * cgra_type.size() + j << " = 0";

						fsnew << std::endl;
					}
				}
			}
			constraintNum++;
		}
		//now write the constraint 1
		for (i = 0; i < cgra_type.size(); i++) {
			fsnew << "c" << constraintNum++ << ": ";
			for (int j = 0; j < finalop.size(); j++) {
				if (j != finalop.size() - 1) {
					fsnew << "x" << i + j * cgra_type.size() << " + " << "z" << i + j * cgra_type.size() << " + ";
				}
				else {
					fsnew << "x" << i + j * cgra_type.size() << " + " << "z" << i + j * cgra_type.size() << " <= " << upper;
				}
			}
			fsnew << std::endl;
		}
		//now write constraint 2
		int times = 0;
		for (int m = 0; m < cgra_type.size(); m++) {
			for (int n = 0; n < cgra_type[m].size(); n++) {
				if (1 && cgra_type[m][n] == 1)
					times++;
			}

		}
		std::cout << "times: " << times << " cgra size: " << cgra_type.size() << std::endl;
		std::cout << "Route path is " << routedPath.size() << std::endl;
		std::cout << "total cgra path are " << ((fans)*cgra_type.size() + routedPath.size()) << " with original inst edges " << finalSrcs.size() << std::endl;
		assert(times == fans * cgra_type.size());
		std::cout << "dumping the constraint 2\n";
		for (i = 0; i < finalSrcs.size(); i++) {
			std::vector<int> vs;
			for (int j = 0; j < ((fans)*cgra_type.size()); j++) {
				int k = 0;
				int src = 0;
				int dest = 0;
				int corresponding = 0;
				int myfals = 0;
				for (int m = 0; m < cgra_type.size(); m++) {
					for (int n = 0; n < cgra_type[m].size(); n++) {
						if (k == j && cgra_type[m][n] == 1) {
							dest = n;
							myfals = 1;
							break;
						}
						else {
							if (1 && cgra_type[m][n] == 1)
								k++;
						}
					}
					if (myfals) {
						src = m;
						break;
					}
				}
				int flags = 0;
				for (int m = 0; m < cgra_type.size(); m++) {
					for (int n = 0; n < cgra_type[m].size(); n++) {
						if (n == src && m == dest) {
							flags = 1;
							break;
						}
						else {
							if (1 && cgra_type[m][n] == 1)
								corresponding++;
						}
					}
					if (flags == 1) {
						//src = m;
						break;
					}
				}
				int actsrc = finalSrcs[i];
				int actdest = finalDsts[i];
				int tflags = 0;
				for (int mms = 0; mms < vs.size(); mms++) {
					if (vs[mms] == j) {
						tflags = 1;
						break;
					}
				}
				if (tflags) {
					//continue;
				}

				if (corresponding != j) {
					if (actsrc * cgra_type.size() + src == actdest * cgra_type.size() + dest && actsrc != actdest) {
						
						assert(0);
					}
					else if (actsrc != actdest) {
						fsnew << "c" << constraintNum++ << ": ";
						fsnew << "x" << actsrc * cgra_type.size() + src << " + " << "x" << actdest * cgra_type.size() + dest << " - 2 y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j /* << " - 2 y" << i * ((fans)*cgra_type.size()) + corresponding*/ << " >= 0";
						fsnew << std::endl;
						fsnew << "c" << constraintNum++ << ": ";
						fsnew << "x" << actsrc * cgra_type.size() + src << " + " << "x" << actdest * cgra_type.size() + dest << " - 2 y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j /*<< " - 2 y" << i * ((fans)*cgra_type.size()) + corresponding */ << " <= 1";
						fsnew << std::endl;
						assert(dest != src);
					}
					else {
						if (src == dest) {
							assert(0);
						}
						else {
							
							fsnew << "c" << constraintNum++ << ": ";
							fsnew << "y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " = 0";
							fsnew << std::endl;
						}
					}
					vs.push_back(j);
					vs.push_back(corresponding);
				}
				else {
					if (actsrc * cgra_type.size() + src == actdest * cgra_type.size() + dest && actsrc != actdest) {
						
						assert(0);
					}
					else if (actsrc != actdest) {
						fsnew << "c" << constraintNum++ << ": ";
						fsnew << "x" << actdest * cgra_type.size() + dest << " + " << "x" << actsrc * cgra_type.size() + src << " - 2 y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " >= 0";
						fsnew << std::endl;
						fsnew << "c" << constraintNum++ << ": ";
						fsnew << "x" << actdest * cgra_type.size() + dest << " + " << "x" << actsrc * cgra_type.size() + src << " - 2 y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " <= 1";
						fsnew << std::endl;
						assert(dest == src);
					}
					else {
						if (src == dest) {
							fsnew << "c" << constraintNum++ << ": ";
							fsnew << "2 x" << actsrc * cgra_type.size() + src << " - 2 y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " = 0";
							fsnew << std::endl;
						}
						else {
							assert(0);
						}
					}
					vs.push_back(j);
				}
				
			}

		}
		std::cout << "dumping the routed\n";
		//routed path constraint
		for (i = 0; i < finalSrcs.size(); i++) {
			
			for (int j = ((fans)*cgra_type.size()); j < ((fans)*cgra_type.size() + routedPath.size()); j++) {
				fsnew << "c" << constraintNum++ << ": ";
				std::vector<int> tmp;
				tmp.clear();
				int flagss = 0;
				for (int m = 0; m < routedPath[j - ((fans)*cgra_type.size())].size(); m++) {
					if (routedPath[j - ((fans)*cgra_type.size())][m] != -1) {
						tmp.push_back(routedPath[j - ((fans)*cgra_type.size())][m]);
						if (flagss) {
							assert(0);
						}
					}
					else {
						flagss = 1;
					}
				}
				if (tmp.size() <= 2) {
					std::cout << "Path is " << tmp.size() << " " << tmp.front() << " " << tmp.back() << std::endl;
				}
				assert(tmp.size() > 2);
				fsnew << "x" << finalSrcs[i] * cgra_type.size() + tmp.front() << " + " << "x" << finalDsts[i] * cgra_type.size() + tmp.back();
				for (int m = 1; m < tmp.size() - 1; m++) {
					fsnew << " + z" << finalSrcs[i] * cgra_type.size() + tmp[m];
				}
				fsnew << " - " << tmp.size() << " y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " >= 0";
				fsnew << std::endl;
				fsnew << "c" << constraintNum++ << ": ";
				fsnew << "x" << finalSrcs[i] * cgra_type.size() + tmp.front() << " + " << "x" << finalDsts[i] * cgra_type.size() + tmp.back();
				for (int m = 1; m < tmp.size() - 1; m++) {
					fsnew << " + z" << finalSrcs[i] * cgra_type.size() + tmp[m];
				}
				fsnew << " - " << tmp.size() << " y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " <= " << tmp.size() - 1;
				fsnew << std::endl;
			}
		}
		std::cout << "dumping the constraint 3\n";
		//finally write constraint 3
		for (i = 0; i < finalSrcs.size(); i++) {
			fsnew << "c" << constraintNum++ << ": ";
			for (int j = 0; j < ((fans)*cgra_type.size() + routedPath.size()); j++) {
				if (j != ((fans)*cgra_type.size() + routedPath.size()) - 1) {
					fsnew << "y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " + ";
				}
				else {
					fsnew << "y" << i * ((fans)*cgra_type.size() + routedPath.size()) + j << " = " << 1;
				}
			}
			fsnew << std::endl;
		}
		fsnew << "Bounds\n";
		fsnew << "Binary\n";
		for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
			fsnew << "x" << i << "\n";
		}
		for (i = 0; i < finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()); i++) {
			if (i != finalSrcs.size() * ((fans)*cgra_type.size() + routedPath.size()) - 1) {
				fsnew << "y" << i << "\n";
			}
			else {
				fsnew << "y" << i << std::endl;
			}
		}
		for (i = 0; i < finalop.size() * cgra_type.size(); i++) {
			fsnew << "z" << i << "\n";
		}
		fsnew << "End\n";
		fsnew.close();
		std::cout << "nodes " << finalop.size() << " edges " << finalSrcs.size() << std::endl;
	}
	else {
		
	}
	
	return mytask;
}
#endif // DEBUG