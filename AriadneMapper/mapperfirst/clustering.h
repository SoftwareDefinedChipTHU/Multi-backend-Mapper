#pragma once
#include <stdio.h>
#include <iostream>
#include <stdlib.h>
#include <vector>
#include <algorithm>
#include <fstream>
#include <math.h>
#include <string>
#include <assert.h>
#include <list> 
#include <map>
#include <queue>
#include <vector>
#include <stack>
#include <iterator>
#include <set>
#include <cmath>
#include <ctime>
#include <random>
#include <utility>
#include <regex>

#include "gurobi_c++.h"


#ifndef CLUSTERS
#define CLUSTERS
#define MAXPENALTY 65536*10
#define MAXITERS 2000
#define CLUSTERPAR 0.01
#define USECONNECTED 1

#define INF 65536*32760
#define FULLYCONNECT 0

#define USEILP 0
//#define ILP//if do not use ilp, notate this
#define ALWAYSROUTE 0

#define MAXNODEDIST 90
#define SPLITLONGDIST 1
#define LONGDISTITER 1
//#define TOPK 10

#define FORGETBUDGET 500

#define TREEGAMA 0.9

#define UPPEROUT 1000

class TaskNode {
public:
	std::vector<TaskNode*> child_nodes;
	std::vector<TaskNode*> parent_nodes;
	int name = 0;
	int node_type = 0;
	int op_num = 0;
	int total_unique_edges = 0;
	int level = 0;
	int inner = 0;
	int depth = 0;
	int clusterWeight = 1;
	std::vector<int> canParallel;

	int scheduleNum = 0;

	TaskNode* inherent = nullptr;
	int inherentEdge = 0;

	std::vector<std::vector<TaskNode*>> child_insts;
};


class Utils {
public:
	std::vector<int> generate_LS(int size, int lsNum) {
		std::vector<int> returnvec;
		int width = (int)(std::sqrt(size));
		for (int i = 0; i < size; i++) {
			if (i >= size - lsNum) {
				returnvec.push_back(1);
			}
			else {
				returnvec.push_back(0);
			}
		}
		return returnvec;
	}
	std::vector<std::vector<int>> generate_CGRA(int size, int routerLike, int keji, int fully) {
		std::vector<std::vector<int>> CGRA_array;
		std::vector<int> tmp;
		for (int i = 0; i < size; i++) {
			tmp.push_back(0);
		}
		for (int i = 0; i < size; i++) {
			CGRA_array.push_back(tmp);
		}
		int width = (int)(std::sqrt(size));
		for (int i = 0; i < size; i++) {
			for (int j = 0; j < size; j++) {
				CGRA_array[i][j] = MAXPENALTY;


			}
			CGRA_array[i][i] = 1;
			CGRA_array[i][(i % width + 1) % width + (i / width) * width] = 1;
			CGRA_array[i][(i % width - 1 + width) % width + (i / width) * width] = 1;
			CGRA_array[i][(i % width) % width + ((i / width + 1) % width) * width] = 1;
			CGRA_array[i][(i % width) % width + ((i / width - 1 + width) % width) * width] = 1;
			if (routerLike == 0) {
				CGRA_array[i][((i % width + 2) % width + ((i / width)) * width)] = 1;

				CGRA_array[i][((i % width - 2 + width) % width + ((i / width)) * width)] = 1;


				CGRA_array[i][(i % width + (((i / width) + 2) % width) * width)] = 1;



				CGRA_array[i][(i % width + (((i / width) - 2 + width) % width) * width)] = 1;
			}
			if (routerLike != 2) {
			CGRA_array[i][((i % width + 1) % width + (((i / width) + 1) % width) * width)] = 1;


			CGRA_array[i][((i % width + 1) % width + (((i / width) - 1 + width) % width) * width)] = 1;


			CGRA_array[i][((i % width - 1 + width) % width + (((i / width) + 1) % width) * width)] = 1;


			CGRA_array[i][((i % width - 1 + width) % width + (((i / width) - 1 + width) % width) * width)] = 1;
			}

			if (keji == 1) {
				CGRA_array[i][((i % width + 2) % width + (((i / width) + 2) % width) * width)] = 1;

				CGRA_array[i][((i % width + 2) % width + (((i / width) - 2 + width) % width) * width)] = 1;

				CGRA_array[i][((i % width - 2 + width) % width + (((i / width) + 2) % width) * width)] = 1;

				CGRA_array[i][((i % width - 2 + width) % width + (((i / width) - 2 + width) % width) * width)] = 1;
			}
		}
		if (fully) {
			for (int i = 0; i < size; i++) {
				for (int j = 0; j < size; j++) {
					CGRA_array[i][j] = 1;
				}
			}
		}
		std::fstream f;
		f.open("CGRA_shape.txt", std::ios::out);
		/*std::cout << "CGRA shape is [\n" << std::endl;
		for (int k = 0; k < CGRA_array.size(); k++) {
			std::cout << "[\n";
			for (int m = 0; m < CGRA_array.size(); m++) {
				std::cout << " " << CGRA_array[k][m];
			}
			std::cout << "]\n";
		}
		std::cout << "]\n";*/
		f << "CGRA shape is [\n" << std::endl;
		for (int k = 0; k < CGRA_array.size(); k++) {
			f << "[\n";
			for (int m = 0; m < CGRA_array.size(); m++) {
				f << " " << CGRA_array[k][m];
			}
			f << "]\n";
		}
		f << "]\n";
		f.close();
		return CGRA_array;
	}

	std::map<std::string, int> dic_task_ch;
	void dic_task_ch_init() {
		dic_task_ch.clear();
		dic_task_ch["mul"] = 3;
		dic_task_ch["add"] = 2;
		dic_task_ch["load"] = 1;
		dic_task_ch["output"] = 7;

		dic_task_ch["const"] = 0;
		dic_task_ch["usub"] = 4;
		dic_task_ch["and"] = 5;
		dic_task_ch["sel"] = 6;

		dic_task_ch["sub"] = 8;
		dic_task_ch["store"] = 9;
		dic_task_ch["arl"] = 10;
		dic_task_ch["div"] = 11;

		dic_task_ch["phiLoop"] = 55;
		dic_task_ch["controlphiLoop"] = 56;
		dic_task_ch["phi"] = 12;
		dic_task_ch["forin"] = 13;

		dic_task_ch["forout"] = 14;
		dic_task_ch["for"] = 15;
		dic_task_ch["forall"] = 16;
		dic_task_ch["lt"] = 17;

		dic_task_ch["gt"] = 18;
		dic_task_ch["eq"] = 19;
		dic_task_ch["or"] = 20;
		dic_task_ch["reverse"] = 21;

		dic_task_ch["passpre"] = 22;
		dic_task_ch["gen"] = 23;
		dic_task_ch["loadi"] = 24;
		dic_task_ch["storei"] = 25;

		dic_task_ch["route"] = 26;
		dic_task_ch["fptoui"] = 27;
		dic_task_ch["uitofp"] = 28;
		dic_task_ch["controlphi"] = 29;

		dic_task_ch["slt"] = 30;
		dic_task_ch["uneq"] = 31;
		dic_task_ch["sgt"] = 32;
		dic_task_ch["sgeq"] = 33;

		dic_task_ch["bor"] = 34;
		dic_task_ch["sleq"] = 35;
		dic_task_ch["loopout"] = 36;
		dic_task_ch["fadd"] = 37;

		dic_task_ch["fmul"] = 38;
		dic_task_ch["fsub"] = 39;
		dic_task_ch["fdiv"] = 40;
		dic_task_ch["band"] = 41;

		dic_task_ch["fptosi"] = 42;
		dic_task_ch["sitofp"] = 43;
		dic_task_ch["geq"] = 44;
		dic_task_ch["leq"] = 45;

		dic_task_ch["bshl"] = 46;
		dic_task_ch["bshr"] = 47;
		dic_task_ch["bshrl"] = 48;
		dic_task_ch["bxor"] = 49;

		dic_task_ch["mergepred"] = 50;
		dic_task_ch["clusterroute"] = 51;
		dic_task_ch["udiv"] = 52;
		dic_task_ch["rem"] = 53;
		dic_task_ch["urem"] = 54;
	}


	int splitNodes(int fan, int maxFan) {
		int k = 0;
		while (k * (maxFan - 1) + maxFan < fan) {
			k++;
		}
		return k;
	}



	void reduceFanOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, int maxFanOut) {
		// Zero preserves the original fan-out instead of adding splitter nodes.
		if (maxFanOut == 0) return;
		int maxNum = 0;
		for (int i = 0; i < opnum.size(); i++) {
			if (maxNum < opnum[i]) {
				maxNum = opnum[i];
			}
		}
		int opnumStart = maxNum + 1;
		int	iter = 0;

		int iterLen = opnum.size();
		std::vector<int> index;
		while (iter < iterLen) {
			//get opnum[iter]'s src num
			int srcNum = 0;
			int allNum = 0;
			allNum = Srcs.size();
			index.clear();
			for (int i = 0; i < allNum; i++) {
				if (Srcs[i] == opnum[iter]) {
					srcNum++;
					index.push_back(i);
				}
			}
			if (srcNum > maxFanOut) {
				int shouldAdd = splitNodes(srcNum, maxFanOut);
				int startEdgeNum = maxFanOut - 1;
				int	lastEdge = opnum[iter];
				for (int k = 0; k < shouldAdd; k++) {
					if (iter == iterLen - 1) {
						opnum.push_back(opnumStart);
						assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
						tasks.push_back(this->dic_task_ch["route"]);
					}
					else {
						opnum.insert(opnum.begin() + iter + 1 + k, opnumStart);
						assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
						tasks.insert(tasks.begin() + iter + 1 + k, this->dic_task_ch["route"]);
					}
					if (k < shouldAdd - 1) {
						for (int m = 0; m < maxFanOut - 1; m++) {
							Srcs[index[startEdgeNum + m]] = opnumStart;
						}
						Srcs.push_back(lastEdge);
						lastEdge = opnumStart;
						Dsts.push_back(opnumStart);
						startEdgeNum = startEdgeNum + maxFanOut - 1;
					}
					else {
						for (int m = 0; m < srcNum - startEdgeNum; m++) {
							Srcs[index[startEdgeNum + m]] = opnumStart;
						}
						Srcs.push_back(lastEdge);
						lastEdge = opnumStart;
						Dsts.push_back(opnumStart);
						//startEdgeNum = startEdgeNum + maxFanOut - 1;
					}
					opnumStart = opnumStart + 1;
				}
			}
			iter++;
			iterLen = opnum.size();
		}
	}

	void reduceFanOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, std::vector<int>& levels, std::vector<int>& inners, std::vector<int>& depths, std::vector<std::vector<int>>& canParallel, int maxFanOut);

	int reduceLongOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, std::vector<int>& levels, std::vector<int>& inners, std::vector<int>& depths, std::vector<std::vector<int>>& canParallel, int maxFanOut);

	std::vector<int> currentOrder;

	int splitLong(int num, int opstart, std::vector<int> opnum, std::vector<int> Srcs, std::vector<int> Dsts);

	std::vector<std::vector<int>> parse_dotprofile(std::string parse_file, int maxFanOut);

	Utils() {
		this->dic_task_ch_init();
	}

	std::vector<TaskNode*> parsedot_new(std::string parse_file, int maxFanOut, std::vector<int>& oriop, std::vector<int>& immop, std::vector<int>& finalop, int II, bool longcut = true);

	std::vector<std::vector<int>> parse_dotCNF(std::string parse_file, int maxFanOut, std::vector<std::vector<int>> cgra_type, std::vector<int> lspe, int upper);
};


class spectralcluster {
public:
	typedef struct Node
	{
		int minIndex; //the index of each node
		double minDist;
		Node(int idx, double dist) :minIndex(idx), minDist(dist) {}
	}tNode;

	std::vector<std::vector<double>> matrixes;
	std::vector<std::vector<double>> D;
	std::vector<std::vector<double>> L;
	std::vector<std::vector<double>> NL;
	std::vector<tNode> clusters;
	std::vector<std::vector<double>> centers;
	double dbEps = std::pow(10, -6);
	int nJt = 1000000;
	std::vector<tNode> clustersBefore;
	double nozero = std::pow(10, -12);
	Utils myu;

	std::vector<TaskNode*> reservedNode;

	std::vector<int> residesCluster;

	typedef struct MinMax
	{
		double Min;
		double Max;
		MinMax(double min, double max) :Min(min), Max(max) {}
	}tMinMax;
	//distance function
	//reload this function if necessary
	//double (*distEclud)(std::vector<double>& v1, std::vector<double>& v2);

	void clear() {
		this->matrixes.clear();
		this->centers.clear();
		this->D.clear();
		this->L.clear();
		this->clusters.clear();
		this->NL.clear();
		this->reservedNode.clear();
	}
	void arrangeDotAsMatrix(std::vector<TaskNode*> opnodes_list) {
		std::vector<double> empt;
		std::vector<double> empt1;
		this->myu.dic_task_ch_init();
		this->clear();
		this->reservedNode = opnodes_list;
		std::cout << "Total ops is " << opnodes_list.size() << "\n";
		for (int i = 0; i < opnodes_list.size(); i++) {
			empt.push_back(0.0);
			empt1.push_back(0.0);
		}
		for (int i = 0; i < opnodes_list.size(); i++) {
			this->matrixes.push_back(empt1);
			this->D.push_back(empt);
			this->L.push_back(empt);
			this->NL.push_back(empt);
		}
		/*for (int i = 0; i < opnodes_list.size(); i++) {
			std::cout << "append " << i << std::endl;
			this->matrixes[i].push_back(0);
			this->D[i].push_back(0);
			this->L[i].push_back(0);
			this->NL[i].push_back(0);
		}*/
		std::cout << "Matrix row is " << this->matrixes.size() << "\n";
		std::cout << "Matrix col is " << this->matrixes[0].size() << "\n";
		for (int i = 0; i < opnodes_list.size(); i++) {
			for (int j = 0; j < opnodes_list[i]->child_nodes.size(); j++) {
				int mynum = 0;
				for (int k = 0; k < opnodes_list.size(); k++) {
					if (opnodes_list[k]->name == opnodes_list[i]->child_nodes[j]->name) {
						mynum = k;
						break;
					}
				}
				assert(mynum < opnodes_list.size());
				if (opnodes_list[mynum]->node_type == this->myu.dic_task_ch["loopout"]) {
					this->matrixes[i][mynum] = 5;
					this->matrixes[mynum][i] = 5;
				}
				else if (opnodes_list[mynum]->node_type == this->myu.dic_task_ch["phi"] || opnodes_list[mynum]->node_type == this->myu.dic_task_ch["controlphi"] || opnodes_list[mynum]->node_type == this->myu.dic_task_ch["phiLoop"] || opnodes_list[mynum]->node_type == this->myu.dic_task_ch["controlphiLoop"]) {
					this->matrixes[i][mynum] = 5;
					this->matrixes[mynum][i] = 5;
				}
				else {
					//std::cout << "Got i " << i << " Got num " << mynum << "\n";
					this->matrixes[i][mynum] = 5;
					this->matrixes[mynum][i] = 5;
				}
				
			}
			for (int j = 0; j < opnodes_list[i]->parent_nodes.size(); j++) {
				int mynum = 0;
				for (int k = 0; k < opnodes_list.size(); k++) {
					if (opnodes_list[k]->name == opnodes_list[i]->parent_nodes[j]->name) {
						mynum = k;
						break;
					}
				}
				if (opnodes_list[mynum]->node_type == this->myu.dic_task_ch["phi"] || opnodes_list[mynum]->node_type == this->myu.dic_task_ch["controlphi"] || opnodes_list[mynum]->node_type == this->myu.dic_task_ch["phiLoop"] || opnodes_list[mynum]->node_type == this->myu.dic_task_ch["controlphiLoop"]) {
					this->matrixes[i][mynum] = 5;
					this->matrixes[mynum][i] = 5;
				}
				else if (opnodes_list[mynum]->node_type == this->myu.dic_task_ch["loopout"]) {
					this->matrixes[i][mynum] = 5;
					this->matrixes[mynum][i] = 5;
				}
				else {
					this->matrixes[i][mynum] = 5;
					this->matrixes[mynum][i] = 5;
				}
			}
		}
		for (int i = 0; i < opnodes_list.size(); i++) {
			for (int j = 0; j < opnodes_list.size(); j++) {
				this->D[i][i] = this->D[i][i] + this->matrixes[i][j];
			}
		}
		for (int i = 0; i < opnodes_list.size(); i++) {
			for (int j = 0; j < opnodes_list.size(); j++) {
				this->L[i][j] = this->D[i][j] - this->matrixes[i][j];
			}
		}
		for (int i = 0; i < opnodes_list.size(); i++) {
			for (int j = 0; j < opnodes_list.size(); j++) {
				this->NL[i][j] = this->L[i][j] / (std::sqrt(this->D[i][i] )+ this->nozero) / (std::sqrt(this->D[j][j]) + this->nozero);
			}
		}
	}
	/**
* @brief ��ʵ�Գƾ��������ֵ�������������ſ˱ȷ�
* �����Ÿ��(Jacobi)������ʵ�Գƾ����ȫ������ֵ����������
* @param pMatrix				����Ϊn*n�����飬���ʵ�Գƾ���
* @param nDim					����Ľ���
* @param pdblVects				����Ϊn*n�����飬������������(���д洢)
* @param dbEps					����Ҫ��
* @param nJt					���ͱ�������������������
* @param pdbEigenValues			����ֵ����
* @return
*/
	bool JacbiCor(double* pMatrix, int nDim, double* pdblVects, double* pdbEigenValues, double dbEps, int nJt)
	{
		for (int i = 0; i < nDim; i++)
		{
			pdblVects[i * nDim + i] = 1.0f;
			for (int j = 0; j < nDim; j++)
			{
				if (i != j)
					pdblVects[i * nDim + j] = 0.0f;
			}
		}

		int nCount = 0;		//��������
		while (1)
		{
			//��pMatrix�ķǶԽ������ҵ����Ԫ��
			double dbMax = pMatrix[1];
			int nRow = 0;
			int nCol = 1;
			for (int i = 0; i < nDim; i++)			//��
			{
				for (int j = 0; j < nDim; j++)		//��
				{
					double d = fabs(pMatrix[i * nDim + j]);

					if ((i != j) && (d > dbMax))
					{
						dbMax = d;
						nRow = i;
						nCol = j;
					}
				}
			}

			if (dbMax < dbEps)     //���ȷ���Ҫ�� 
				break;

			if (nCount > nJt)       //����������������
				break;

			nCount++;

			double dbApp = pMatrix[nRow * nDim + nRow];
			double dbApq = pMatrix[nRow * nDim + nCol];
			double dbAqq = pMatrix[nCol * nDim + nCol];

			//������ת�Ƕ�
			double dbAngle = 0.5 * atan2(-2 * dbApq, dbAqq - dbApp);
			double dbSinTheta = sin(dbAngle);
			double dbCosTheta = cos(dbAngle);
			double dbSin2Theta = sin(2 * dbAngle);
			double dbCos2Theta = cos(2 * dbAngle);

			pMatrix[nRow * nDim + nRow] = dbApp * dbCosTheta * dbCosTheta +
				dbAqq * dbSinTheta * dbSinTheta + 2 * dbApq * dbCosTheta * dbSinTheta;
			pMatrix[nCol * nDim + nCol] = dbApp * dbSinTheta * dbSinTheta +
				dbAqq * dbCosTheta * dbCosTheta - 2 * dbApq * dbCosTheta * dbSinTheta;
			pMatrix[nRow * nDim + nCol] = 0.5 * (dbAqq - dbApp) * dbSin2Theta + dbApq * dbCos2Theta;
			pMatrix[nCol * nDim + nRow] = pMatrix[nRow * nDim + nCol];

			for (int i = 0; i < nDim; i++)
			{
				if ((i != nCol) && (i != nRow))
				{
					int u = i * nDim + nRow;	//p  
					int w = i * nDim + nCol;	//q
					dbMax = pMatrix[u];
					pMatrix[u] = pMatrix[w] * dbSinTheta + dbMax * dbCosTheta;
					pMatrix[w] = pMatrix[w] * dbCosTheta - dbMax * dbSinTheta;
				}
			}

			for (int j = 0; j < nDim; j++)
			{
				if ((j != nCol) && (j != nRow))
				{
					int u = nRow * nDim + j;	//p
					int w = nCol * nDim + j;	//q
					dbMax = pMatrix[u];
					pMatrix[u] = pMatrix[w] * dbSinTheta + dbMax * dbCosTheta;
					pMatrix[w] = pMatrix[w] * dbCosTheta - dbMax * dbSinTheta;
				}
			}

			//������������
			for (int i = 0; i < nDim; i++)
			{
				int u = i * nDim + nRow;		//p   
				int w = i * nDim + nCol;		//q
				dbMax = pdblVects[u];
				pdblVects[u] = pdblVects[w] * dbSinTheta + dbMax * dbCosTheta;
				pdblVects[w] = pdblVects[w] * dbCosTheta - dbMax * dbSinTheta;
			}

		}

		//������ֵ���������Լ�����������������,����ֵ��pMatrix���Խ����ϵ�Ԫ��
		std::map<double, int> mapEigen;
		for (int i = 0; i < nDim; i++)
		{
			pdbEigenValues[i] = pMatrix[i * nDim + i];

			mapEigen.insert(std::make_pair(pdbEigenValues[i], i));
		}

		double* pdbTmpVec = new double[nDim * nDim];
		std::map<double, int>::reverse_iterator iter = mapEigen.rbegin();
		for (int j = 0; iter != mapEigen.rend(), j < nDim; ++iter, ++j)
		{
			for (int i = 0; i < nDim; i++)
			{
				pdbTmpVec[i * nDim + j] = pdblVects[i * nDim + iter->second];
			}

			//����ֵ��������
			pdbEigenValues[j] = iter->first;
		}

		//�趨������
		for (int i = 0; i < nDim; i++)
		{
			double dSumVec = 0;
			for (int j = 0; j < nDim; j++)
				dSumVec += pdbTmpVec[j * nDim + i];
			if (dSumVec < 0)
			{
				for (int j = 0; j < nDim; j++)
					pdbTmpVec[j * nDim + i] *= -1;
			}
		}

		memcpy(pdblVects, pdbTmpVec, sizeof(double) * nDim * nDim);
		delete[]pdbTmpVec;

		return 1;
	}

	tMinMax getMinMax(std::vector<std::vector<double>> pdbvec, int idx)
	{
		double min, max;
		pdbvec[0].at(idx) > pdbvec[1].at(idx) ? (max = pdbvec[0].at(idx), min = pdbvec[1].at(idx)) : (max = pdbvec[1].at(idx), min = pdbvec[0].at(idx));

		for (int i = 2; i < pdbvec.size(); i++)
		{
			if (pdbvec[i].at(idx) < min)	min = pdbvec[i].at(idx);
			else if (pdbvec[i].at(idx) > max) max = pdbvec[i].at(idx);
			else continue;
		}

		tMinMax tminmax(min, max);
		return tminmax;
	}
	
	double defaultDistEclud(std::vector<double>& v1, std::vector<double>& v2)
	{
		double sum = 0;
		int size = v1.size();
		for (int i = 0; i < size; i++)
		{
			sum += (v1[i] - v2[i]) * (v1[i] - v2[i]);
		}
		return sum/(size+1);
	}

	void randCent(std::vector<std::vector<double>> pdbvec, int clusterCount)
	{
		
		//init centroids
		this->centers.clear();
		std::vector<double> vec(pdbvec[0].size(), 0);
		for (int i = 0; i < clusterCount; i++)
			this->centers.push_back(vec);

		//set values by column
		srand(time(NULL));
		for (int j = 0; j < pdbvec[0].size(); j++)
		{
			tMinMax tminmax = getMinMax(pdbvec, j);
			double rangeIdx = tminmax.Max - tminmax.Min;
			for (int i = 0; i < clusterCount; i++)
			{
				/* generate float data between 0 and 1 */
				this->centers[i].at(j) = tminmax.Min + rangeIdx * (rand() / (double)RAND_MAX);
			}
		}
	}
	

	void kmeans(std::vector<std::vector<double>> pdbvec, int clusterNum, int uppers, int connects) {
		this->clusters.clear();
		tNode node(-1, -1);
		int nowiter = 0;
		for (int i = 0; i < pdbvec.size(); i++) {
			this->clusters.push_back(node);
		}
		//initial cluster center
		this->randCent(pdbvec, clusterNum);
		bool clusterChanged = true;
		std::vector<int> ts;
		for (int i = 0; i < clusterNum; i++) {
			ts.push_back(0);
		}
		//the termination condition can also be the loops less than	some number such as 1000
		std::vector<tNode> bestC;
		int bestE = INT_MAX;
		while (clusterChanged)
		{
			clusterChanged = false;
			
			
			for (int i = 0; i < pdbvec.size(); i++)
			{
				int minIndex = -1;
				double minDist = std::pow(10,20);
				for (int j = 0; j < clusterNum; j++)
				{
					if (ts[j] < uppers) {
						minDist = this->defaultDistEclud(this->centers[j], pdbvec[i]);
						minIndex = j;
						break;
					}
				}
				for (int j = 0; j < clusterNum; j++)
				{
					double distJI = this->defaultDistEclud(this->centers[j], pdbvec[i]);
					if (distJI < minDist && ts[j] < uppers)
					{
						minDist = distJI;
						minIndex = j;
						
					}
				}
				if (this->clusters[i].minIndex != minIndex)
				{
					clusterChanged = true;
					ts[minIndex]++;
					if (this->clusters[i].minIndex != -1) {
						ts[this->clusters[i].minIndex]--;
					}
					
					this->clusters[i].minIndex = minIndex;
					this->clusters[i].minDist = minDist;
					
					assert(ts[minIndex] <= uppers);
				}
			}

			//step two : update the centroids
			for (int cent = 0; cent < clusterNum; cent++)
			{
				std::vector<double> vec(pdbvec[0].size(), 0);
				int cnt = 0;
				for (int i = 0; i < pdbvec.size(); i++)
				{
					if (this->clusters[i].minIndex == cent)
					{
						++cnt;
						//sum of two vectors
						for (int j = 0; j < pdbvec[0].size(); j++)
						{
							vec[j] += pdbvec[i].at(j);
						}
					}
				}

				//mean of the vector and update the centroids[cent]
				for (int i = 0; i < pdbvec[0].size(); i++)
				{
					if (cnt != 0)	vec[i] /= cnt;
					this->centers[cent].at(i) = vec[i];
				}
			}
			nowiter++;
			int currentE = this->evalEdges(clusterNum, connects);
			if (currentE <= bestE) {
				bestC = this->clusters;
				bestE = currentE;
			}
			if (nowiter > MAXITERS) {
				std::cout << "reach max iters\n";
				break;
			}
		}
		this->clusters = bestC;
	}

	void SeqCut(int upper, int clusterNum, int average, std::vector<TaskNode*> opnodes_list) {
		this->arrangeDotAsMatrix(opnodes_list);
		//int clusterNum = opnodes_list.size() / upper + 1;
		int k = 0;
		std::vector<int> clusterN;
		for (int i = 0; i < clusterNum; i++) {
			clusterN.push_back(0);
		}
		this->clusters.clear();
		tNode node(-1, -1);
		int nowiter = 0;
		for (int i = 0; i < opnodes_list.size(); i++) {
			this->clusters.push_back(node);
		}
		for (int i = 0; i < opnodes_list.size(); i++) {
			if (clusterN[k] < average) {
				this->clusters[i].minIndex = k;
				clusterN[k]++;
			}
			else {
				k = k + 1;
				this->clusters[i].minIndex = k;
				clusterN[k]++;
			}
		}
	}
	
	void NCut(int k, int clusterNum, int upper, int connects, std::vector<TaskNode*> opnodes_list) {
		//first get the matrix of the opnodelist
		this->arrangeDotAsMatrix(opnodes_list);
		//the calculate the pdbvec
		double* pdbvec = new double[this->NL.size() * this->NL.size()];
		double* pmatrix = new double[this->NL.size() * this->NL.size()];
		double* pval = new double[this->NL.size()];
		for (int i = 0; i < this->NL.size(); i++) {
			for (int j = 0; j < this->NL.size(); j++) {
				pmatrix[i * this->NL.size() + j] = this->NL[i][j];
			}
		}
		this->JacbiCor(pmatrix, this->NL.size(), pdbvec, pval, this->dbEps, this->nJt);
		//fetch the first k vec
		std::vector<std::vector<double>> pdbvecNew;
		std::vector<double> tmp;
		for (int i = 0; i < k; i++) {
			tmp.push_back(0);
		}
		for (int i = 0; i < this->NL.size(); i++) {
			pdbvecNew.push_back(tmp);
		}
		for (int i = 0; i < this->NL.size(); i++) {
			for (int j = 0; j < k; j++) {
				pdbvecNew[i][j] = pdbvec[i * k + j];//pdbvec stored by column
			}
		}
		//then normalize it through col
		double total = 0.0;
		for (int i = 0; i < this->NL.size(); i++) {
			total = 0.0;
			for (int j = 0; j < k; j++) {
				total = total + std::pow(pdbvecNew[i][j], 2);//pdbvec stored by column
			}
			for (int j = 0; j < k; j++) {
				pdbvecNew[i][j] = pdbvecNew[i][j] / (std::sqrt(total) + this->nozero);
			}
		}
		//then fit the data by kmeans
		this->kmeans(pdbvecNew, clusterNum, upper, connects);
	}

	std::vector<TaskNode*> dumpTasks(int clusterNum, int connects, std::vector<int>& oriop, std::vector<int>& immop, std::vector<int>& finalop) {
		std::vector<TaskNode*> tasks;
		//first check the edges per-cluster
		//collecting edges
		std::vector<int> tmp;
		std::vector<std::vector<int>> clusterEdgeNum;
		for (int i = 0; i < clusterNum; i++) {
			clusterEdgeNum.push_back(tmp);
		}
		assert(this->clusters.size() == this->reservedNode.size());
		for (int i = 0; i < this->clusters.size(); i++) {
			for (int j = 0; j < this->reservedNode[i]->parent_nodes.size(); j++) {
				int flags = 0;
				int finall = 0;
				for (int l = 0; l < this->clusters.size(); l++) {
					if (this->reservedNode[l]->name == this->reservedNode[i]->parent_nodes[j]->name) {
						finall = l;
						break;
					}
				}
				//std::cout << this->clusters[i].minIndex << std::endl;
				for (int l = 0; l < clusterEdgeNum[this->clusters[i].minIndex].size(); l++) {
					if (clusterEdgeNum[this->clusters[i].minIndex][l] == this->clusters[finall].minIndex) {
						flags = 1;
						break;
					}
				}
				if (flags == 0) {
					clusterEdgeNum[this->clusters[i].minIndex].push_back(this->clusters[finall].minIndex);
				}
			}

			for (int j = 0; j < this->reservedNode[i]->child_nodes.size(); j++) {
				int flags = 0;
				int finall = 0;
				for (int l = 0; l < this->clusters.size(); l++) {
					if (this->reservedNode[l]->name == this->reservedNode[i]->child_nodes[j]->name) {
						finall = l;
						break;
					}
				}
				for (int l = 0; l < clusterEdgeNum[this->clusters[i].minIndex].size(); l++) {
					if (clusterEdgeNum[this->clusters[i].minIndex][l] == this->clusters[finall].minIndex) {
						flags = 1;
						break;
					}
				}
				if (flags == 0) {
					clusterEdgeNum[this->clusters[i].minIndex].push_back(this->clusters[finall].minIndex);
				}
			}
		}
		//check is it safe?
		for (int i = 0; i < clusterNum; i++) {
			//std::cout << "Cluster " << i << " has edges " << clusterEdgeNum[i].size() << std::endl;
			//assert(clusterEdgeNum[i].size() <= connects);
		}
		//get edges and weights
		std::vector<int> clusterWeights;
		std::vector<int> possessLS;
		std::vector<std::vector<int>> clusterEdgeNum0;
		std::vector<std::vector<int>> detailedEdges0;
		for (int i = 0; i < clusterNum; i++) {
			clusterEdgeNum0.push_back(tmp);
			clusterWeights.push_back(0);
			detailedEdges0.push_back(tmp);
		}
		std::vector<std::vector<int>> clusterEdgeNum1;
		std::vector<std::vector<std::vector<int>>> detailedEdges1;
		std::vector<std::vector<int>> emp;
		for (int i = 0; i < clusterNum; i++) {

		}
		for (int i = 0; i < clusterNum; i++) {
			clusterEdgeNum1.push_back(tmp);
			possessLS.push_back(0);
			detailedEdges1.push_back(emp);
		}

		for (int i = 0; i < this->clusters.size(); i++) {
			clusterWeights[this->clusters[i].minIndex]++;
			if (this->reservedNode[i]->node_type == this->myu.dic_task_ch["loadi"] || this->reservedNode[i]->node_type == this->myu.dic_task_ch["storei"]) {
				possessLS[this->clusters[i].minIndex] = 1;
			}
			for (int j = 0; j < this->reservedNode[i]->parent_nodes.size(); j++) {
				int flags = 0;
				int finall = 0;
				for (int l = 0; l < this->clusters.size(); l++) {
					if (this->reservedNode[l]->name == this->reservedNode[i]->parent_nodes[j]->name) {
						finall = l;
						break;
					}
				}
				for (int l = 0; l < clusterEdgeNum0[this->clusters[i].minIndex].size(); l++) {
					if (clusterEdgeNum0[this->clusters[i].minIndex][l] == this->clusters[finall].minIndex) {
						flags = 1;
						break;
					}
				}
				if (flags == 0) {
					clusterEdgeNum0[this->clusters[i].minIndex].push_back(this->clusters[finall].minIndex);
				}
			}

			for (int j = 0; j < this->reservedNode[i]->child_nodes.size(); j++) {
				int flags = 0;
				int finall = 0;
				for (int l = 0; l < this->clusters.size(); l++) {
					if (this->reservedNode[l]->name == this->reservedNode[i]->child_nodes[j]->name) {
						finall = l;
						break;
					}
				}
				int numbers = 0;
				for (int l = 0; l < clusterEdgeNum1[this->clusters[i].minIndex].size(); l++) {
					if (clusterEdgeNum1[this->clusters[i].minIndex][l] == this->clusters[finall].minIndex) {
						flags = 1;
						numbers = l;
						break;
					}
				}
				if (flags == 0) {
					clusterEdgeNum1[this->clusters[i].minIndex].push_back(this->clusters[finall].minIndex);
					detailedEdges1[this->clusters[i].minIndex].push_back(tmp);
					detailedEdges1[this->clusters[i].minIndex].back().push_back(i);
				}
				else {
					int find = 0;
					for (int l = 0; l < detailedEdges1[this->clusters[i].minIndex][numbers].size(); l++) {
						if (detailedEdges1[this->clusters[i].minIndex][numbers][l] == i) {
							find = 1;
							
							break;
						}
					}
					if (find == 0)
						detailedEdges1[this->clusters[i].minIndex][numbers].push_back(i);
				}
			}
			int finalsize = 0;
			for (int j = 0; j < detailedEdges1[this->clusters[i].minIndex].size(); j++) {
				finalsize += detailedEdges1[this->clusters[i].minIndex][j].size();
			}
			//assert(finalsize == this->reservedNode[i]->child_nodes.size());
		}
		std::cout << "*****************************************************************\n";
		for (int i = 0; i < clusterNum; i++) {
			//std::cout << "Cluster " << i << " has weights " << clusterWeights[i] << std::endl;
			//assert(clusterEdgeNum[i].size() <= connects);
		}

		//eliminate empty clusters
		

		//now make tasks
		std::vector<int> tParallel;
		oriop.clear();
		immop.clear();
		finalop.clear();
		for (int i = 0; i < clusterNum; i++) {
			
			TaskNode* t = new TaskNode();
			oriop.push_back(i);
			immop.push_back(i);
			finalop.push_back(i);
			t->op_num = i;
			t->name = t->op_num;
			if (possessLS[i]) {
				t->node_type = this->myu.dic_task_ch["loadi"];
			}
			else {
				t->node_type = this->myu.dic_task_ch["output"];
			}

			t->total_unique_edges = clusterEdgeNum0[i].size() + clusterEdgeNum1[i].size();
			t->level = 0;
			t->inner = 0;
			t->depth = 0;
			t->canParallel = tParallel;
			t->clusterWeight = clusterWeights[i];

			tasks.push_back(t);
			
		}
		for (int i = 0; i < clusterNum; i++) {
			//make child
			for (int j = 0; j < clusterEdgeNum1[i].size(); j++) {
				tasks[i]->child_nodes.push_back(tasks[clusterEdgeNum1[i][j]]);
				std::vector<TaskNode*> ttt;
				for (int m = 0; m < detailedEdges1[i][j].size(); m++) {
					ttt.push_back(this->reservedNode[detailedEdges1[i][j][m]]);
				}
				tasks[i]->child_insts.push_back(ttt);
			}
			//make parent
			for (int j = 0; j < clusterEdgeNum0[i].size(); j++) {
				tasks[i]->parent_nodes.push_back(tasks[clusterEdgeNum0[i][j]]);
			}
		}

		std::vector<TaskNode*> newtask;
		int nc = 0;
		std::vector<tNode> ccc = this->clusters;
		
		for (int i = 0; i < clusterNum; i++) {
			if (clusterWeights[i] != 0) {
				tasks[i]->op_num = nc;
				tasks[i]->name = nc++;
				newtask.push_back(tasks[i]);
				for (int j = 0; j < this->clusters.size(); j++) {
					if (ccc[j].minIndex == i) {
						this->clusters[j].minIndex = tasks[i]->op_num;
					}
				}
			}
		}
		

		int c = 0;
		std::cout << "*****************************************************************\n";
		int opnum = 0;
		for (int i = 0; i < clusterNum; i++) {
			if (clusterWeights[i] != 0) {
				//std::cout << "Cluster " << c << " has non-empty edges " << tasks[i]->total_unique_edges << std::endl;
				if (tasks[i]->child_nodes.size() > connects) {
					//std::cout << "child_size is large " << tasks[i]->child_nodes.size() << "\n";
				}
				//assert(tasks[i]->child_nodes.size() <= connects);
				if (tasks[i]->parent_nodes.size() > connects) {
					//std::cout << "parent_size is large " << tasks[i]->parent_nodes.size() << "\n";
				}
				//assert(tasks[i]->parent_nodes.size() <= connects);
				//std::cout << "Cluster " << c++ << " has non-empty weights " << clusterWeights[i] << std::endl;
				opnum += clusterWeights[i];
			}
			//assert(clusterEdgeNum[i].size() <= connects);
		}
		assert(opnum == this->reservedNode.size());
		return newtask;
	}

	double evalEdges(int clusterNum, int ave) {
		//get edges and weights
		std::vector<int> clusterWeights;
		std::vector<int> possessLS;
		std::vector<int> tmp;
		std::vector<std::vector<int>> clusterEdgeNum0;
		std::vector<std::vector<int>> detailedEdges0;
		for (int i = 0; i < clusterNum; i++) {
			clusterEdgeNum0.push_back(tmp);
			clusterWeights.push_back(0);
			detailedEdges0.push_back(tmp);
		}
		std::vector<std::vector<int>> clusterEdgeNum1;
		std::vector<std::vector<std::vector<int>>> detailedEdges1;
		std::vector<std::vector<int>> emp;
		for (int i = 0; i < clusterNum; i++) {

		}
		for (int i = 0; i < clusterNum; i++) {
			clusterEdgeNum1.push_back(tmp);
			possessLS.push_back(0);
			detailedEdges1.push_back(emp);
		}

		int penaltys = 0;
		for (int i = 0; i < this->clusters.size(); i++) {
			clusterWeights[this->clusters[i].minIndex]++;
			if (this->reservedNode[i]->node_type == this->myu.dic_task_ch["loadi"] || this->reservedNode[i]->node_type == this->myu.dic_task_ch["storei"]) {
				possessLS[this->clusters[i].minIndex] = 1;
			}
			for (int j = 0; j < this->reservedNode[i]->parent_nodes.size(); j++) {
				int flags = 0;
				int finall = 0;
				for (int l = 0; l < this->clusters.size(); l++) {
					if (this->reservedNode[l]->name == this->reservedNode[i]->parent_nodes[j]->name) {
						finall = l;
						break;
					}
				}
				for (int l = 0; l < clusterEdgeNum0[this->clusters[i].minIndex].size(); l++) {
					if (clusterEdgeNum0[this->clusters[i].minIndex][l] == this->clusters[finall].minIndex) {
						flags = 1;
						break;
					}
				}
				if (flags == 0) {
					clusterEdgeNum0[this->clusters[i].minIndex].push_back(this->clusters[finall].minIndex);
				}
			}

			for (int j = 0; j < this->reservedNode[i]->child_nodes.size(); j++) {
				int flags = 0;
				int finall = 0;
				for (int l = 0; l < this->clusters.size(); l++) {
					if (this->reservedNode[l]->name == this->reservedNode[i]->child_nodes[j]->name) {
						finall = l;
						break;
					}
				}
				int numbers = 0;
				for (int l = 0; l < clusterEdgeNum1[this->clusters[i].minIndex].size(); l++) {
					if (clusterEdgeNum1[this->clusters[i].minIndex][l] == this->clusters[finall].minIndex) {
						flags = 1;
						numbers = l;
						break;
					}
				}
				if (flags == 0) {
					clusterEdgeNum1[this->clusters[i].minIndex].push_back(this->clusters[finall].minIndex);
					detailedEdges1[this->clusters[i].minIndex].push_back(tmp);
					detailedEdges1[this->clusters[i].minIndex].back().push_back(i);
				}
				else {
					int find = 0;
					for (int l = 0; l < detailedEdges1[this->clusters[i].minIndex][numbers].size(); l++) {
						if (detailedEdges1[this->clusters[i].minIndex][numbers][l] == i) {
							find = 1;

							break;
						}
					}
					if (find == 0)
						detailedEdges1[this->clusters[i].minIndex][numbers].push_back(i);
				}
			}
			int finalsize = 0;
			for (int j = 0; j < detailedEdges1[this->clusters[i].minIndex].size(); j++) {
				finalsize += detailedEdges1[this->clusters[i].minIndex][j].size();
			}
			//assert(finalsize == this->reservedNode[i]->child_nodes.size());
		}
		//std::cout << "*****************************************************************\n";
		int totalEdges = 0;
		
		for (int i = 0; i < clusterNum; i++) {
			//std::cout << "Cluster " << i << " has weights " << clusterWeights[i] << std::endl;
			//assert(clusterEdgeNum[i].size() <= connects);
			totalEdges += clusterEdgeNum0[i].size();
			totalEdges += clusterEdgeNum1[i].size();
			penaltys += std::abs(ave - clusterWeights[i]);
			
		}
		
		return (double)totalEdges + CLUSTERPAR * (double)penaltys;
	}

	void LDGPartitioner(int upper, int clusterNum, int connects, std::vector<TaskNode*> opnodes_list) {
		this->arrangeDotAsMatrix(opnodes_list);
		//int MAXITER = 10000;
		//int nowiter = 0;
		srand(time(NULL));
		assert( clusterNum >= opnodes_list.size() / upper + 1);
		int k = 0;
		std::vector<int> clusterN;
		for (int i = 0; i < clusterNum; i++) {
			clusterN.push_back(0);
		}
		this->clusters.clear();
		tNode node(-1, -1);
		int nowiter = 0;
		for (int i = 0; i < opnodes_list.size(); i++) {
			this->clusters.push_back(node);
		}
		std::vector<int> orders;
		for (int i = 0; i < opnodes_list.size(); i++) {
			orders.push_back(i);
		}
		std::vector<tNode> Bestclusters;
		double bestEdges = 65536;
		int ave = opnodes_list.size() / clusterNum;
		if (opnodes_list.size() % clusterNum != 0) {
			ave = ave + 1;
		}
		double minni = -std::pow(10, 12);
		double averageNode = (double)opnodes_list.size() / clusterNum;
		this->SeqCut(upper, clusterNum, ave, opnodes_list);
		bestEdges = this->evalEdges(clusterNum, ave);
		Bestclusters = this->clusters;
		std::cout << "\nGet cluster scores " << this->evalEdges(clusterNum, ave) << std::endl;
		double bc = 65536;
		while (nowiter < MAXITERS) {
			if (nowiter % 1000 == 0) {
				std::cout << "\r\b start partitioning with " << nowiter << " / " << MAXITERS << " current ave is " << ave;
			}
			for (int i = 0; i < opnodes_list.size(); i++) {
				this->clusters[i].minIndex = -1;
			}
			for (int i = 0; i < clusterNum; i++) {
				clusterN[i] = 0;
			}
			orders.clear();
			std::vector<int> randCenter;
			double cran = (double)(rand() % 65536);
			
			for (int i = 0; i < opnodes_list.size(); i++) {
				
				orders.push_back(i);
			}
			std::random_shuffle(orders.begin(), orders.end());	
			
			if (cran / 65536 < 0.01) {
				for (int i = 0; i < clusterNum; i++) {
					randCenter.push_back(orders[i]);
				}
			}
			else {
				for (int i = 0; i < clusterNum; i++) {
					int adders = ave;
					if (i == clusterNum - 1) {
						adders = opnodes_list.size() - (clusterNum - 1) * ave;
					}
					int ks = rand() % adders;
					if (ks < 0) {
						ks = -ks;
						ks = ks % adders;
					}

					randCenter.push_back(ks + i * ave);
				}
			}
			for (int i = 0; i < clusterNum; i++) {
				this->clusters[randCenter[i]].minIndex = i;
				clusterN[i]++;
			}
			for (int i = 0; i < clusterNum; i++) {
				/*this->clusters[randCenter[i]].minIndex = i;
				clusterN[i]++;*/
				if (USECONNECTED) {
					int m = 0;
					std::vector<int> chCH;
					std::vector<int> paPA;
					std::vector<int> chorder;
					std::vector<int> paorder;
					for (int n = 0; n < opnodes_list[randCenter[i]]->parent_nodes.size(); n++) {
						paorder.push_back(n);
					}
					for (int n = 0; n < opnodes_list[randCenter[i]]->child_nodes.size(); n++) {
						chorder.push_back(n);
					}
					std::random_shuffle(paorder.begin(), paorder.end());
					std::random_shuffle(chorder.begin(), chorder.end());
					int mt0 = 0;
					int mt1 = 0;
					while (m < ave &&( chCH.size()!= opnodes_list[randCenter[i]]->child_nodes.size()||paPA.size()!= opnodes_list[randCenter[i]]->parent_nodes.size())) {
						double kkt = (double)(rand() % 65536);
						if (kkt / 65536 < 0.3 && chCH.size()!= opnodes_list[randCenter[i]]->child_nodes.size() || paPA.size() == opnodes_list[randCenter[i]]->parent_nodes.size()) {
							int choosenChild = 0;
							while (true) {
								choosenChild = chorder[mt0++];
								int f = 0;
								if (f == 0) {
									chCH.push_back(choosenChild);
									int ordersss = 0;
									int fk = 0;
									for (int nc = 0; nc < opnodes_list.size(); nc++) {
										if (opnodes_list[nc]->name == opnodes_list[randCenter[i]]->child_nodes[choosenChild]->name) {
											fk = 1;
											ordersss = nc;
											break;
										}
									}
									if (this->clusters[ordersss].minIndex == -1) {
										m++;
									}
									break;
								}
							}
						}
						else {
							int choosenP = 0;
							while (true) {
								choosenP = paorder[mt1++];
								int f = 0;
								
								if (f == 0) {
									paPA.push_back(choosenP);
									int ordersss = 0;
									int fk = 0;
									for (int nc = 0; nc < opnodes_list.size(); nc++) {
										if (opnodes_list[nc]->name == opnodes_list[randCenter[i]]->parent_nodes[choosenP]->name) {
											fk = 1;
											ordersss = nc;
											break;
										}
									}
									if (this->clusters[ordersss].minIndex == -1) {
										m++;
									}
									break;
								}
							}
						}
						
					}
					//now m fills
					for (int n = 0; n < chCH.size(); n++) {
						int ordersss = 0;
						int f = 0;
						for (int nc = 0; nc < opnodes_list.size(); nc++) {
							if (opnodes_list[nc]->name == opnodes_list[randCenter[i]]->child_nodes[chCH[n]]->name) {
								f = 1;
								ordersss = nc;
								break;
							}
						}
						if (this->clusters[ordersss].minIndex == -1) {


							this->clusters[ordersss].minIndex = i;
							clusterN[i]++;
						}
					}

					for (int n = 0; n < paPA.size(); n++) {
						int ordersss = 0;
						int f = 0;
						for (int nc = 0; nc < opnodes_list.size(); nc++) {
							if (opnodes_list[nc]->name == opnodes_list[randCenter[i]]->parent_nodes[paPA[n]]->name) {
								f = 1;
								ordersss = nc;
								break;
							}
						}
						if (this->clusters[ordersss].minIndex == -1) {
							this->clusters[ordersss].minIndex = i;
							clusterN[i]++;
						}
					}
				}
				//orders.insert(orders.begin(), randCenter[i]);
			}
			/*for (int i = 0; i < clusterNum; i++) {
				this->clusters[orders[i]].minIndex = i;
				clusterN[i]++;
			}*/

			for (int i = 0; i < opnodes_list.size(); i++) {
				if (this->clusters[orders[i]].minIndex != -1) {
					continue;
				}
				const int vertex = orders[i];
				const TaskNode* candidate = opnodes_list[vertex];
				std::vector<double> scores;
				for (int j = 0; j < clusterNum; j++) {
					scores.push_back(minni);
				}
				for (int j = 0; j < clusterNum; j++) {
					if (clusterN[j] < upper) {
						double curSize = clusterN[j];
						double weight = (1 - curSize / averageNode);
						double neighbors = 0;
						double offset = 0;
						double toff = 0;
						for (int m = 0; m < opnodes_list.size(); m++) {
							if (this->clusters[m].minIndex != -1 && this->clusters[m].minIndex == j) {
								int find = 0;
								for (int n = 0; n < opnodes_list[m]->child_nodes.size(); n++) {
									if (opnodes_list[m]->child_nodes[n]->name == candidate->name && candidate->name != opnodes_list[m]->name) {
										find++;
										offset += std::abs(candidate->name - opnodes_list[m]->name);
										break;
									}
									toff += std::abs(candidate->name - opnodes_list[m]->name);
								}
								if (1) {
									for (int n = 0; n < opnodes_list[m]->parent_nodes.size(); n++) {
										if (opnodes_list[m]->parent_nodes[n]->name == candidate->name && candidate->name != opnodes_list[m]->name) {
											find++;
											offset += std::abs(candidate->name - opnodes_list[m]->name);
											break;
										}
										toff += std::abs(candidate->name - opnodes_list[m]->name);
									}
								}
								if (find >= 1) {
									neighbors = neighbors + find;
								}
							}
						}
						if (neighbors != 0) {
							scores[j] = (neighbors) * (weight);
						}
						else {
							scores[j] = (toff - offset) / (toff + 1) * weight;
						}
					}
				}
				double maxScore = minni;
				int maxC = 0;
				for (int j = 0; j < clusterNum; j++) {
					if (scores[j] > maxScore) {
						maxC = j;
						maxScore = scores[j];
					}
				}
				this->clusters[vertex].minIndex = maxC;
				clusterN[maxC]++;
			}
			for (int i = 0; i < opnodes_list.size(); i++) {
				assert(this->clusters[i].minIndex != -1);
				assert(this->clusters[i].minIndex < clusterNum);
			}
			nowiter++;
			double currentEdges = this->evalEdges(clusterNum, ave);
			if (currentEdges <= bc) {
				bc = currentEdges;
			}
			if (currentEdges <= bestEdges) {
				Bestclusters = this->clusters;
				bestEdges = currentEdges;
			}
			/*else if (currentEdges == bestEdges) {

				break;
			}*/
			else {
				int maxes = 65536;
				int mines = 0;
				if ((double)(rand() % (maxes - mines + 1)) / (maxes - mines + 1) < 0.0001 * 0) {
					Bestclusters = this->clusters;
					bestEdges = currentEdges;
				}
			}
		}
		std::cout << "\nGet cluster scores " << bc << std::endl;
		std::cout << "\nFinish partition\n";
		this->clusters = Bestclusters;
	}
	std::vector<TaskNode*> oritasks;
	void cuttingOut(int connects, int cgra_len, int upper, std::vector<TaskNode*>& tasks, std::vector<int>& oriop, std::vector<int>& immop, std::vector<int>& finalop) {
		this->clustersBefore = this->clusters;
		this->oritasks = tasks;
		int clusterNum = tasks.size();
		int startNum = clusterNum;
		int it = 0;
		int iterLen= tasks.size();
		std::vector<int> tParallel;
		//oriop.clear();
		//immop.clear();
		finalop.clear();
		oriop.clear();
		for (int i = 0; i < this->clusters.size(); i++) {
			this->residesCluster.push_back(this->clusters[i].minIndex);
		}
		
		while(it<iterLen) {
			//cutting here
			if (tasks[it]->child_nodes.size() > connects) {
				TaskNode* lats = tasks[it];
				int toSplit = this->myu.splitNodes(tasks[it]->child_nodes.size(), connects);
				std::cout << "total is " << tasks[it]->child_nodes.size() << " to split is " << toSplit << " with ratio " << connects << "\n";
				std::vector<TaskNode*> bk = tasks[it]->child_nodes;
				std::vector<std::vector<TaskNode*>> bk2 = tasks[it]->child_insts;
				if (tasks[it]->inherent != nullptr && bk.size() != bk2.size()) {
					std::cout << bk.size() << bk2.size() << "\n";
				}
				assert(bk.size() == bk2.size());
				int lastIn = it;
				for (int i = 0; i < toSplit; i++) {
					TaskNode* t = new TaskNode();
					t->op_num = startNum++;
					t->name = t->op_num;
					
					t->node_type = this->myu.dic_task_ch["clusterroute"];
					

					t->total_unique_edges = 0;
					t->level = 0;
					t->inner = 0;
					t->depth = 0;
					t->canParallel = tParallel;
					//t->clusterWeight = 0;
					t->parent_nodes.push_back(lats);
					
					if (i != toSplit - 1) {
						std::vector<TaskNode*> tmpt;
						std::vector<std::vector<TaskNode*>> tts;
						for (int j = 0; j < connects - 1; j++) {
							tmpt.push_back(bk[(i) * (connects - 1) + j]);
							tts.push_back(bk2[(i) * (connects - 1) + j]);
							
						}
						std::vector<TaskNode*> finaltt;
						std::vector<TaskNode*> cnt;
						for (int j = (i) * (connects - 1) + connects - 1; j < bk.size(); j++) {
							for (int m = 0; m < bk2[j].size(); m++) {
								finaltt.push_back(bk2[j][m]);
								int flagss = 0;
								for (int n = 0; n < cnt.size(); n++) {
									if (cnt[n]->name == bk2[j][m]->name) {
										flagss = 1;
										break;
									}
								}
								if (!flagss) {
									cnt.push_back(bk2[j][m]);
								}
							}
						}
						tts.push_back(cnt);
						for (int j = 0; j < tmpt.size(); j++) {
							int sk = 0;
							int f = 0;
							for (int c = 0; c < tmpt[j]->parent_nodes.size(); c++) {
								if (tmpt[j]->parent_nodes[c]->op_num == tasks[it]->op_num) {
									sk = c;
									f = 1;
									break;
								}
							}
							assert(f == 1);
							tmpt[j]->parent_nodes.erase(tmpt[j]->parent_nodes.begin() + sk);
							tmpt[j]->parent_nodes.push_back(lats);
						}
						tmpt.push_back(t);
						lats->child_nodes = tmpt;
						
						lats->child_insts = tts;
						t->clusterWeight = cnt.size();
						
						t->inherent = lats;
						t->inherentEdge = tmpt.size() - 1;
					}
					else {
						std::vector<TaskNode*> tmpt;
						std::vector<std::vector<TaskNode*>> tts;
						for (int j = 0; j < connects - 1; j++) {
							tmpt.push_back(bk[(i) * (connects - 1) + j]);
							tts.push_back(bk2[(i) * (connects - 1) + j]);
						}
						std::vector<TaskNode*> finaltt;
						std::vector<TaskNode*> cnt;
						for (int j = (i) * (connects - 1) + connects - 1; j < bk.size(); j++) {
							for (int m = 0; m < bk2[j].size(); m++) {
								finaltt.push_back(bk2[j][m]);
								int flagss = 0;
								for (int n = 0; n < cnt.size(); n++) {
									if (cnt[n]->name == bk2[j][m]->name) {
										flagss = 1;
										break;
									}
								}
								if (!flagss) {
									cnt.push_back(bk2[j][m]);
								}
							}
						}
						tts.push_back(cnt);
						for (int j = 0; j < tmpt.size(); j++) {
							int sk = 0;
							int f = 0;
							for (int c = 0; c < tmpt[j]->parent_nodes.size(); c++) {
								if (tmpt[j]->parent_nodes[c]->op_num == tasks[it]->op_num) {
									sk = c;
									f = 1;
									break;
								}
							}
							assert(f == 1);
							tmpt[j]->parent_nodes.erase(tmpt[j]->parent_nodes.begin() + sk);
							tmpt[j]->parent_nodes.push_back(lats);
						}
						tmpt.push_back(t);
						lats->child_nodes = tmpt;
						
						lats->child_insts = tts;
						t->clusterWeight = cnt.size();
						t->inherent = lats;
						t->inherentEdge = tmpt.size() - 1;

						tmpt.clear();
						tts.clear();
						assert(bk.size() - (toSplit) * (connects - 1) >= 0);
						assert(bk.size() - (toSplit) * (connects - 1) <= connects);
						for (int j = 0; j < bk.size() - (toSplit) * (connects - 1); j++) {
							tmpt.push_back(bk[(i + 1) * (connects - 1) + j]);
							tts.push_back(bk2[(i + 1) * (connects - 1) + j]);
						}
						//tmpt.push_back(t);
						t->child_nodes = tmpt;
						for (int j = 0; j < tmpt.size(); j++) {
							int sk = 0;
							int f = 0;
							for (int c = 0; c < tmpt[j]->parent_nodes.size(); c++) {
								if (tmpt[j]->parent_nodes[c]->op_num == tasks[it]->op_num) {
									sk = c;
									f = 1;
									break;
								}
							}
							assert(f == 1);
							tmpt[j]->parent_nodes.erase(tmpt[j]->parent_nodes.begin() + sk);
							tmpt[j]->parent_nodes.push_back(t);
						}
						t->child_insts = tts;
					}
					lats = t;
					if (lastIn != tasks.size() - 1) {
						tasks.insert(tasks.begin() + lastIn + 1, t);
						lastIn++;
					}
					else {
						tasks.push_back(t);
						lastIn++;
					}
					
					
				}
				

			}
			it++;
			iterLen = tasks.size();
		}
		int toal = 0;
		std::cout << "************************************\n";
		std::cout << "split nodes is " << tasks.size() << "\n";
		for (int i = 0; i < tasks.size(); i++) {
			finalop.push_back(i);
			/*std::cout << "Final children at cluster " << i << " is " << tasks[i]->child_nodes.size() << "\n";
			std::cout << "Final parent at cluster " << i << " is " << tasks[i]->parent_nodes.size() << "\n";*/
			toal += tasks[i]->clusterWeight;
		}
		assert(toal <= cgra_len * upper);
	}

	void ILPPartition(int upper, int clusterNum, int ave, std::vector<TaskNode*> opnodes_list) {
		this->arrangeDotAsMatrix(opnodes_list);
		this->clusters.clear();
		tNode node(-1, -1);
		int nowiter = 0;
		for (int i = 0; i < opnodes_list.size(); i++) {
			this->clusters.push_back(node);
		}

		GRBEnv env = GRBEnv(true);
		env.set("LogFile", "PILP.log");
		env.start();

		GRBModel model = GRBModel(env);
		model.set(GRB_DoubleParam_TimeLimit, 240);

		// Create variables
		GRBVar* x = new GRBVar[opnodes_list.size() * clusterNum];
		GRBVar* y = new GRBVar[clusterNum * clusterNum];
		x = model.addVars(opnodes_list.size() * clusterNum, GRB_BINARY);
		y = model.addVars(clusterNum * clusterNum, GRB_BINARY);
		GRBLinExpr obj = 0.0;
		for (int i = 0; i < clusterNum * clusterNum; i++) {
			int s = 0;
			for (int j = 0; j < i; j++) {
				if (j * j == i) {
					s = 1;
				}
			}
			if (s != 1) {
				obj -= y[i];
			}
		}
		model.setObjective(obj, GRB_MAXIMIZE);

		for (int i = 0; i < opnodes_list.size(); i++) {
			GRBLinExpr exp0 = 0.0;
			for (int j = 0; j < clusterNum; j++) {
				exp0 += x[i * clusterNum + j];
			}
			model.addConstr(exp0 == 1);
		}
		
		for (int i = 0; i < clusterNum; i++) {
			GRBLinExpr exp0 = 0.0;
			for (int j = 0; j < opnodes_list.size(); j++) {
				exp0 += x[i + j * clusterNum];
			}
			model.addConstr(exp0 <= ave);
		}

		for (int mcmc = 0; mcmc < clusterNum * clusterNum; mcmc++) {
			GRBQuadExpr exp0 = 0.0;
			int cscs = 0;
			for (int i = 0; i < opnodes_list.size(); i++) {
				
				for (int j = 0; j < opnodes_list[i]->child_nodes.size(); j++) {
					//exp0 += x[i + j * clusterNum];
					int mmm = 0;
					int ft = 0;
					for (int kc = 0; kc < opnodes_list.size(); kc++) {
						if (opnodes_list[kc]->name == opnodes_list[i]->child_nodes[j]->name) {
							mmm = kc;
							ft = 1;
							break;
						}
					}
					assert(ft == 1);
					cscs++;
					exp0 += (x[i * clusterNum + mcmc % clusterNum] * x[mmm * clusterNum + mcmc / clusterNum]);
					
				}
				
			}
			assert(cscs > 0);
			exp0 -= y[mcmc] * cscs;
			model.addQConstr(exp0 <= 0);
			model.addQConstr(exp0 >= 1 - cscs);
		}

		// Optimize model
		std::cout << "Opt start\n";
		model.optimize();
		std::cout << "Opt over\n";

		for (int i = 0; i < opnodes_list.size(); i++) {
			int tf = 0;
			for (int j = 0; j < clusterNum; j++) {
				if (x[i * clusterNum + j].get(GRB_DoubleAttr_X)) {
					tf = 1;
					this->clusters[i].minIndex = j;
					break;
				}
			}
			assert(tf == 1);
		}
		std::cout << "Get cluster scores " << this->evalEdges(clusterNum, ave) << std::endl;
		std::cout << "ILP cluster over\n";
	}
	std::vector<int> ori;
	std::vector<int> imm;
	std::vector<int> finalop;
	
};

#endif // !1
