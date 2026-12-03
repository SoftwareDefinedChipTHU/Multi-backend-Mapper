#pragma once
#include "clustering.h"
#include <array>
#include <cstdint>
#include <memory>
#include <unordered_set>

#ifndef MCTSMapper
#define MCTSMapper


//class TaskNode {
//public:
//    std::vector<TaskNode*> child_nodes;
//    std::vector<TaskNode*> parent_nodes;
//    int name = 0;
//    int node_type = 0;
//    int op_num = 0;
//    int total_unique_edges = 0;
//    int level = 0;
//    int inner = 0;
//    int depth = 0;
//    std::vector<int> canParallel;
//};

//class Utils {
//public:
//    std::vector<int> generate_LS(int size, int lsNum) {
//        std::vector<int> returnvec;
//        int width = (int)(std::sqrt(size));
//        for (int i = 0; i < size; i++) {
//            if (i >= size - lsNum) {
//                returnvec.push_back(1);
//            }
//            else {
//                returnvec.push_back(0);
//            }
//        }
//        return returnvec;
//    }
//    std::vector<std::vector<int>> generate_CGRA(int size, int routerLike, int keji, int fully) {
//        std::vector<std::vector<int>> CGRA_array;
//        std::vector<int> tmp;
//        for (int i = 0; i < size; i++) {
//            tmp.push_back(0);
//        }
//        for (int i = 0; i < size; i++) {
//            CGRA_array.push_back(tmp);
//        }
//        int width = (int)(std::sqrt(size));
//        for (int i = 0; i < size; i++) {
//            for (int j = 0; j < size; j++) {
//                CGRA_array[i][j] = MAXPENALTY;
//
//
//            }
//            CGRA_array[i][i] = 1;
//            CGRA_array[i][(i % width + 1) % width + (i / width) * width] = 1;
//            CGRA_array[i][(i % width - 1 + width) % width + (i / width) * width] = 1;
//            CGRA_array[i][(i % width) % width + ((i / width + 1) % width) * width] = 1;
//            CGRA_array[i][(i % width) % width + ((i / width - 1 + width) % width) * width] = 1;
//            if (routerLike == 0) {
//                CGRA_array[i][((i % width + 2) % width + ((i / width)) * width)] = 1;
//
//                CGRA_array[i][((i % width - 2 + width) % width + ((i / width)) * width)] = 1;
//
//
//                CGRA_array[i][(i % width + (((i / width) + 2) % width) * width)] = 1;
//
//
//
//                CGRA_array[i][(i % width + (((i / width) - 2 + width) % width) * width)] = 1;
//            }
//            CGRA_array[i][((i % width + 1) % width + (((i / width) + 1) % width) * width)] = 1;
//
//
//            CGRA_array[i][((i % width + 1) % width + (((i / width) - 1 + width) % width) * width)] = 1;
//
//
//            CGRA_array[i][((i % width - 1 + width) % width + (((i / width) + 1) % width) * width)] = 1;
//
//
//            CGRA_array[i][((i % width - 1 + width) % width + (((i / width) - 1 + width) % width) * width)] = 1;
//
//            if (keji == 1) {
//                CGRA_array[i][((i % width + 2) % width + (((i / width) + 2) % width) * width)] = 1;
//
//                CGRA_array[i][((i % width + 2) % width + (((i / width) - 2 + width) % width) * width)] = 1;
//
//                CGRA_array[i][((i % width - 2 + width) % width + (((i / width) + 2) % width) * width)] = 1;
//
//                CGRA_array[i][((i % width - 2 + width) % width + (((i / width) - 2 + width) % width) * width)] = 1;
//            }
//        }
//        if (fully) {
//            for (int i = 0; i < size; i++) {
//                for (int j = 0; j < size; j++) {
//                    CGRA_array[i][j] = 1;
//                }
//            }
//        }
//        std::fstream f;
//        f.open("CGRA_shape.txt", std::ios::out);
//        /*std::cout << "CGRA shape is [\n" << std::endl;
//        for (int k = 0; k < CGRA_array.size(); k++) {
//            std::cout << "[\n";
//            for (int m = 0; m < CGRA_array.size(); m++) {
//                std::cout << " " << CGRA_array[k][m];
//            }
//            std::cout << "]\n";
//        }
//        std::cout << "]\n";*/
//        f << "CGRA shape is [\n" << std::endl;
//        for (int k = 0; k < CGRA_array.size(); k++) {
//            f << "[\n";
//            for (int m = 0; m < CGRA_array.size(); m++) {
//                f << " " << CGRA_array[k][m];
//            }
//            f << "]\n";
//        }
//        f << "]\n";
//        f.close();
//        return CGRA_array;
//    }
//
//    std::map<std::string, int> dic_task_ch;
//    void dic_task_ch_init() {
//        dic_task_ch.clear();
//        dic_task_ch["mul"] = 3;
//        dic_task_ch["add"] = 2;
//        dic_task_ch["load"] = 1;
//        dic_task_ch["output"] = 7;
//
//        dic_task_ch["const"] = 0;
//        dic_task_ch["usub"] = 4;
//        dic_task_ch["and"] = 5;
//        dic_task_ch["sel"] = 6;
//
//        dic_task_ch["sub"] = 8;
//        dic_task_ch["store"] = 9;
//        dic_task_ch["arl"] = 10;
//        dic_task_ch["div"] = 11;
//
//        dic_task_ch["phiLoop"] = 37;
//        dic_task_ch["controlphiLoop"] = 38;
//        dic_task_ch["phi"] = 12;
//        dic_task_ch["forin"] = 13;
//
//        dic_task_ch["forout"] = 14;
//        dic_task_ch["for"] = 15;
//        dic_task_ch["forall"] = 16;
//        dic_task_ch["lt"] = 17;
//
//        dic_task_ch["gt"] = 18;
//        dic_task_ch["eq"] = 19;
//        dic_task_ch["or"] = 20;
//        dic_task_ch["reverse"] = 21;
//
//        dic_task_ch["passpre"] = 22;
//        dic_task_ch["gen"] = 23;
//        dic_task_ch["loadi"] = 24;
//        dic_task_ch["storei"] = 25;
//
//        dic_task_ch["route"] = 26;
//        dic_task_ch["fptoui"] = 27;
//        dic_task_ch["uitofp"] = 28;
//        dic_task_ch["controlphi"] = 29;
//
//        dic_task_ch["slt"] = 30;
//        dic_task_ch["uneq"] = 31;
//        dic_task_ch["sgt"] = 32;
//        dic_task_ch["sgeq"] = 33;
//
//        dic_task_ch["bor"] = 34;
//        dic_task_ch["sleq"] = 35;
//        dic_task_ch["loopout"] = 36;
//        dic_task_ch["fadd"] = 37;
//
//        dic_task_ch["fmul"] = 38;
//        dic_task_ch["fsub"] = 39;
//        dic_task_ch["fdiv"] = 40;
//        dic_task_ch["band"] = 41;
//
//        dic_task_ch["fptosi"] = 42;
//        dic_task_ch["sitofp"] = 43;
//        dic_task_ch["geq"] = 44;
//        dic_task_ch["leq"] = 45;
//
//        dic_task_ch["bshl"] = 46;
//        dic_task_ch["bshr"] = 47;
//        dic_task_ch["bshrl"] = 48;
//        dic_task_ch["bxor"] = 49;
//
//        dic_task_ch["mergepred"] = 50;
//    }
//
//    
//    int splitNodes(int fan, int maxFan) {
//        int k = 0;
//        while (k * (maxFan - 1) + maxFan < fan) {
//            k++;
//        }
//        return k;
//    }
//
//    void reduceFanOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, int maxFanOut) {
//        int maxNum = 0;
//        for (int i = 0; i < opnum.size(); i++) {
//            if (maxNum < opnum[i]) {
//                maxNum = opnum[i];
//            }
//        }
//        int opnumStart = maxNum + 1;
//        int	iter = 0;
//
//        int iterLen = opnum.size();
//        std::vector<int> index;
//        while (iter < iterLen) {
//            //get opnum[iter]'s src num
//            int srcNum = 0;
//            int allNum = 0;
//            allNum = Srcs.size();
//            index.clear();
//            for (int i = 0; i < allNum; i++) {
//                if (Srcs[i] == opnum[iter]) {
//                    srcNum++;
//                    index.push_back(i);
//                }
//            }
//            if (srcNum > maxFanOut) {
//                int shouldAdd = splitNodes(srcNum, maxFanOut);
//                int startEdgeNum = maxFanOut - 1;
//                int	lastEdge = opnum[iter];
//                for (int k = 0; k < shouldAdd; k++) {
//                    if (iter == iterLen - 1) {
//                        opnum.push_back(opnumStart);
//                        assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
//                        tasks.push_back(this->dic_task_ch["route"]);
//                    }
//                    else {
//                        opnum.insert(opnum.begin() + iter + 1 + k, opnumStart);
//                        assert(this->dic_task_ch.find("route") != this->dic_task_ch.end());
//                        tasks.insert(tasks.begin() + iter + 1 + k, this->dic_task_ch["route"]);
//                    }
//                    if (k < shouldAdd - 1) {
//                        for (int m = 0; m < maxFanOut - 1; m++) {
//                            Srcs[index[startEdgeNum + m]] = opnumStart;
//                        }
//                        Srcs.push_back(lastEdge);
//                        lastEdge = opnumStart;
//                        Dsts.push_back(opnumStart);
//                        startEdgeNum = startEdgeNum + maxFanOut - 1;
//                    }
//                    else {
//                        for (int m = 0; m < srcNum - startEdgeNum; m++) {
//                            Srcs[index[startEdgeNum + m]] = opnumStart;
//                        }
//                        Srcs.push_back(lastEdge);
//                        lastEdge = opnumStart;
//                        Dsts.push_back(opnumStart);
//                        //startEdgeNum = startEdgeNum + maxFanOut - 1;
//                    }
//                    opnumStart = opnumStart + 1;
//                }
//            }
//            iter++;
//            iterLen = opnum.size();
//        }
//    }
//
//    void reduceFanOut(std::vector<int>& tasks, std::vector<int>& opnum, std::vector<int>& Srcs, std::vector<int>& Dsts, std::vector<int>& levels, std::vector<int>& inners, std::vector<int>& depths, std::vector<std::vector<int>>& canParallel, int maxFanOut);
//
//    std::vector<std::vector<int>> parse_dotprofile(std::string parse_file, int maxFanOut);
//
//    Utils() {
//        this->dic_task_ch_init();
//    }
//
//    std::vector<TaskNode*> parsedot_new(std::string parse_file, int maxFanOut, std::vector<int>& oriop, std::vector<int>& immop, std::vector<int>& finalop);
//
//    std::vector<std::vector<int>> parse_dotCNF(std::string parse_file, int maxFanOut, std::vector<std::vector<int>> cgra_type, std::vector<int> lspe, int upper);
//};




/*
dic_task_ch = { 'mul': 3, 'add' : 2, 'load' : 1, 'output' : 7, 'const' : 0, 'usub' : 4, 'and' : 5, 'sel' : 6, 'sub' : 8,
                   'store' : 9, 'arl' : 10, 'div' : 11, 'phiLoop' : 37, 'controlphiLoop' : 38, 'phi' : 12, 'forin' : 13,
                   'forout' : 14, 'for' : 15, 'forall' : 16,
                   'lt' : 17, 'gt' : 18, 'eq' : 19, 'or' : 20, 'reverse' : 21, 'passpre' : 22, 'gen' : 23, 'loadi' : 24,
                   'storei' : 25, 'route' : 26, 'fptoui' : 27, 'uitofp' : 28, 'controlphi' : 29, 'slt' : 30, 'seq' : 31,
                   'sgt' : 32, 'sgeq' : 33,
                   'bor' : 34, 'sleq' : 35, 'loopout' : 36, 'fadd' : 37, 'fmul' : 38, 'fsub' : 39, 'fdiv' : 40,
                   'band' : 41,'fptosi' : 42, 'sitofp' : 43 }*/







class TaskGraphStorage {
public:
    TaskGraphStorage() = default;

    explicit TaskGraphStorage(const std::vector<TaskNode*>& nodes) {
        adopt(nodes);
    }

    TaskGraphStorage(const TaskGraphStorage&) = delete;
    TaskGraphStorage& operator=(const TaskGraphStorage&) = delete;

    ~TaskGraphStorage() {
        for (TaskNode* node : owned_nodes_) {
            delete node;
        }
    }

    void adopt(const std::vector<TaskNode*>& nodes) {
        for (TaskNode* node : nodes) {
            if (node != nullptr && known_nodes_.insert(node).second) {
                owned_nodes_.push_back(node);
            }
        }
    }

private:
    std::vector<TaskNode*> owned_nodes_;
    std::unordered_set<TaskNode*> known_nodes_;
};

enum class RouteCostMode {
    Piecewise,
    Smooth
};

// Per-run values: copied with Env, never shared as mutable process globals.
struct MctsParameters {
    double gama = std::sqrt(2.0) / 2.0;
    double theta = std::sqrt(2.0);
    double lambda = std::sqrt(2.0) / 2.0;
    double route_barrier_eta = 1.0;

    double highq_reward(int progress, double quality_delta, double variance,
                        int distribution_penalty, int pe_count) const {
        return progress - gama * quality_delta * quality_delta - theta * variance
            - static_cast<double>(distribution_penalty) / pe_count * lambda;
    }

    bool operator==(const MctsParameters& other) const {
        return gama == other.gama && theta == other.theta &&
            lambda == other.lambda && route_barrier_eta == other.route_barrier_eta;
    }
};

enum class PlacementMode : std::uint8_t {
    Direct,
    Routed
};

enum class MappingStatus : std::uint8_t {
    Running = 0,
    Complete = 1,
    Blocked = 2
};

struct AvailableActions {
    MappingStatus status = MappingStatus::Blocked;
    std::vector<int> actions;
    std::vector<int> preferred_actions;

    const std::vector<int>& selection_actions() const {
        return preferred_actions.empty() ? actions : preferred_actions;
    }
};

struct RouteResult {
    double distance = INF;
    std::vector<int> path;
};

struct RouterOptions {
    bool enabled = false;
    int slots = 16;
    int topology = 1;
};

class Env;

// Lightweight result on the active serial path.  The map conversion keeps the
// legacy threaded implementation source-compatible until it is retired.
struct StepChoice {
    int action = -1;
    Env* state = nullptr;

    operator int() const {
        return action;
    }

    operator std::map<int, Env*>() const {
        return { { action, state } };
    }
};

// Keep the first 64 PE bits inline; allocate more words only for larger arrays.
class PeMask {
    std::uint64_t first_word_ = 0;
    std::vector<std::uint64_t> extra_words_;

public:
    explicit PeMask(std::size_t pe_count = 0)
        : extra_words_(pe_count == 0 ? 0 : (pe_count - 1) / 64, 0) {}

    void set(std::size_t pe) {
        const std::uint64_t bit = std::uint64_t(1) << (pe % 64);
        if (pe < 64) first_word_ |= bit;
        else extra_words_[pe / 64 - 1] |= bit;
    }

    void reset(std::size_t pe) {
        const std::uint64_t bit = std::uint64_t(1) << (pe % 64);
        if (pe < 64) first_word_ &= ~bit;
        else extra_words_[pe / 64 - 1] &= ~bit;
    }

    bool contains(std::size_t pe) const {
        if (pe < 64) return (first_word_ & (std::uint64_t(1) << pe)) != 0;
        const std::size_t word = pe / 64 - 1;
        return word < extra_words_.size() &&
            (extra_words_[word] & (std::uint64_t(1) << (pe % 64))) != 0;
    }

    bool any() const {
        if (first_word_ != 0) return true;
        for (std::uint64_t word : extra_words_) {
            if (word != 0) return true;
        }
        return false;
    }

    void intersect_with(const PeMask& other) {
        first_word_ &= other.first_word_;
        for (std::size_t i = 0; i < extra_words_.size(); ++i) {
            extra_words_[i] &= i < other.extra_words_.size() ? other.extra_words_[i] : 0;
        }
    }

    void union_with(const PeMask& other) {
        first_word_ |= other.first_word_;
        if (extra_words_.size() < other.extra_words_.size()) {
            extra_words_.resize(other.extra_words_.size(), 0);
        }
        for (std::size_t i = 0; i < other.extra_words_.size(); ++i) {
            extra_words_[i] |= other.extra_words_[i];
        }
    }
};

// Data produced while parsing/building the CGRA does not change during an
// MCTS search.  Keep it behind one shared owner so an Env clone only copies
// the mapping state that a rollout can actually mutate.
struct EnvProblemData {
    std::vector<std::vector<int>> cgra_type;
    std::vector<int> lspe;
    std::vector<TaskNode*> opnodes_list;
    std::vector<int> oriop;
    std::vector<int> immop;
    std::vector<int> finalop;
    std::shared_ptr<TaskGraphStorage> task_graph;
    Utils myutil;
    spectralcluster sc;
    std::vector<std::vector<int>> connectionPEs;
    std::vector<PeMask> outgoing_pe_masks;
    std::vector<PeMask> incoming_pe_masks;
    PeMask memory_pe_mask;
    std::string parse_file;
};

class Env {
private:
    std::shared_ptr<EnvProblemData> problem_data_;
    std::array<AvailableActions, 2> legal_actions_cache_;
    std::array<bool, 2> legal_actions_cache_valid_{{ false, false }};

public:
    signed int routing_penalty = 0;
    int current_node = 0;
    int num_nodes = 0;
    int II = 1;
    bool high_quality = false;
    bool rollout_routing = false;
    bool child_lookahead = false;
    bool commit_fallback = false;
    bool frontier_guard = false;
    bool remainestimate = false;
    int backtrack_depth = 0;
    int backtrack_stride = 1;
    bool autoB = false;
    MctsParameters parameters;
    RouteCostMode route_cost_mode = RouteCostMode::Piecewise;
    int upper = 16;
    int maxInst = 0;
    int current_II = 0;
    std::vector<std::vector<int>> op_mapping_list;
    std::vector<int> current_routepe;
    std::vector<std::vector<int>> current_routepair;
    std::vector<std::vector<int>> pe_mapping_list;
    std::vector<std::vector<int>> resolvedPair;
    std::map<int, std::vector<int>> alias;
    bool use_router = false;
    int router_slots = 16;
    int router_like = 1;
    std::vector<int> router_entries;
    std::map<int, std::vector<int>> router_alias;
    std::map<int, std::map<int, int>> router_parent;
    std::vector<std::vector<int>> router_link_load;
    double router_route_cost = 0;
    std::vector<std::vector<int>>& cgra_type;
    std::vector<int>& lspe;
    std::vector<TaskNode*>& opnodes_list;
    int cgra_len = 0;
    std::string& parse_file;
    int should_route = 0;
    int maxFanOut = 0;
    std::vector<std::vector<int>> routingPath;
    std::vector<std::vector<int>> routingNodePair;
    std::vector<int>& oriop;
    std::vector<int>& immop;
    std::vector<int>& finalop;
    std::vector<std::shared_ptr<TaskNode>> addedRoute;
    std::vector<std::vector<int>> route_mapping_list;
    std::shared_ptr<TaskGraphStorage>& task_graph;
    Utils& myutil;

    int useCluster = 0;

    spectralcluster& sc;

    std::vector<std::vector<int>>& connectionPEs;

private:
    explicit Env(std::shared_ptr<EnvProblemData> problem_data)
        : problem_data_(std::move(problem_data)),
          cgra_type(problem_data_->cgra_type),
          lspe(problem_data_->lspe),
          opnodes_list(problem_data_->opnodes_list),
          parse_file(problem_data_->parse_file),
          oriop(problem_data_->oriop),
          immop(problem_data_->immop),
          finalop(problem_data_->finalop),
          task_graph(problem_data_->task_graph),
          myutil(problem_data_->myutil),
          sc(problem_data_->sc),
          connectionPEs(problem_data_->connectionPEs) {}

public:

    void constructConnectionPE() {
        this->invalidate_legal_actions();
        this->connectionPEs.clear();
        const std::size_t pe_count = static_cast<std::size_t>(this->cgra_len);
        problem_data_->outgoing_pe_masks.assign(pe_count, PeMask(pe_count));
        problem_data_->incoming_pe_masks.assign(pe_count, PeMask(pe_count));
        problem_data_->memory_pe_mask = PeMask(pe_count);
        std::vector<int> c;
        for (int i = 0; i < this->cgra_len; i++) {
            c.clear();
            for (int j = 0; j < this->cgra_len; j++) {
                if (this->cgra_type[i][j] < MAXPENALTY) {
                    c.push_back(j);
                    problem_data_->outgoing_pe_masks[i].set(j);
                    problem_data_->incoming_pe_masks[j].set(i);
                }
            }
            this->connectionPEs.push_back(c);
            if (this->lspe[i] != 0) {
                problem_data_->memory_pe_mask.set(i);
            }
        }
    }
    
    Env() : Env(std::make_shared<EnvProblemData>()) {}
    ~Env() = default;
    Env(std::string parse_file, int cgra_len,int should_route, int maxFanOut,int upper, int II,
        bool high_quality = false,
        RouteCostMode route_cost_mode = RouteCostMode::Piecewise,
        bool longcut = true, RouterOptions router = RouterOptions()) : Env() {
        this->use_router = router.enabled;
        this->router_slots = router.slots;
        this->router_like = router.topology;
        this->upper = upper;
        this->parse_file = parse_file;
        this->cgra_len = cgra_len;
        this->should_route = should_route;
        this->maxFanOut = maxFanOut;
        this->high_quality = high_quality;
        this->route_cost_mode = route_cost_mode;
        this->current_II = 0;
        this->II = II;
        std::cout << "total_instruction_type number is " << this->myutil.dic_task_ch.size() << std::endl;
        if (upper > 1) {
            this->cgra_type = this->myutil.generate_CGRA(cgra_len, router_like, 0, FULLYCONNECT);
            this->lspe = this->myutil.generate_LS(cgra_len, 2*std::sqrt(cgra_len));
            this->constructConnectionPE();
        }
        else if(II == 1) {
            this->cgra_type = this->myutil.generate_CGRA(cgra_len, router_like, 0, FULLYCONNECT);
            this->lspe = this->myutil.generate_LS(cgra_len, cgra_len);
            this->constructConnectionPE();
        }
        else {
            this->cgra_type = this->myutil.generate_CGRA(cgra_len, router_like, 0, FULLYCONNECT);
            this->lspe = this->myutil.generate_LS(cgra_len, cgra_len);
            this->constructConnectionPE();
        }
        this->reset_router_state();
        this->opnodes_list = this->myutil.parsedot_new(parse_file, maxFanOut, this->oriop, this->immop, this->finalop, this->II, longcut);
        this->task_graph = std::make_shared<TaskGraphStorage>(this->opnodes_list);
        std::vector<int> tmp;
        tmp.push_back(-1);
        tmp.push_back(-1);
        this->num_nodes = this->finalop.size();
        for (int i = 0; i < this->finalop.size(); i++) {
            //this->pe_mapping_list.push_back(-1);
            tmp.clear();
            tmp.push_back(-1);
            tmp.push_back(-1);
            this->op_mapping_list.push_back(tmp);
        }
        for (int i = 0; i < cgra_len; i++) {
            tmp.clear();
            for (int j = 0; j < this->II; j++) {
                tmp.push_back(-1);
            }
            this->pe_mapping_list.push_back(tmp);
            //this->op_mapping_list.push_back(tmp);
        }

    }
    void reset_router_state() {
        router_alias.clear();
        router_parent.clear();
        router_route_cost = 0;
        router_entries.assign(use_router ? cgra_len : 0, 0);
        router_link_load.assign(use_router ? cgra_len : 0,
            std::vector<int>(use_router ? cgra_len : 0, 0));
    }
    double router_reward(double reward, double cost_before) const {
        return use_router ? reward - parameters.lambda *
            (router_route_cost - cost_before) / cgra_len : reward;
    }
    void reset() {
        this->invalidate_legal_actions();
        this->alias.clear();
        this->reset_router_state();
        this->op_mapping_list.clear();
        this->current_node = 0;
        this->routing_penalty = 0;
        this->maxInst = 0;
        this->current_routepe.clear();
        this->current_routepair.clear();
        this->pe_mapping_list.clear();
        this->resolvedPair.clear();
        this->current_II = 0;
        
        this->routingNodePair.clear();
        this->routingPath.clear();
        this->oriop.clear();
        this->immop.clear();
        this->finalop.clear();
        this->addedRoute.clear();
        this->route_mapping_list.clear();

        std::vector<TaskNode*> parsed_nodes = this->myutil.parsedot_new(parse_file, maxFanOut, this->oriop, this->immop, this->finalop, this->II);
        this->task_graph = std::make_shared<TaskGraphStorage>(parsed_nodes);
        this->opnodes_list = std::move(parsed_nodes);
        this->num_nodes = static_cast<int>(this->finalop.size());
        std::vector<int> tmp;
        tmp.push_back(-1);
        tmp.push_back(-1);
        for (int i = 0; i < this->finalop.size(); i++) {
            //this->pe_mapping_list.push_back(-1);
            tmp.clear();
            tmp.push_back(-1);
            tmp.push_back(-1);
            this->op_mapping_list.push_back(tmp);
        }
        for (int i = 0; i < this->cgra_len; i++) {
            //tmp[0] = 0;
            tmp.clear();
            for (int j = 0; j < this->II; j++) {
                tmp.push_back(-1);
            }
            this->pe_mapping_list.push_back(tmp);
            //this->op_mapping_list.push_back(tmp);
        }
        
        
    }
    void adoptTaskGraphNodes(const std::vector<TaskNode*>& nodes) {
        if (this->task_graph == nullptr) {
            this->task_graph = std::make_shared<TaskGraphStorage>();
        }
        this->task_graph->adopt(nodes);
    }
    int splits = 0;
    std::vector<int> _find_available_pe();
    std::vector<int> _find_available_pelist(int route_weight);
    std::vector<int> _find_available_pe_route();
    bool preserves_child_domains(int action) const;
    const AvailableActions& legal_actions(PlacementMode mode);
    void invalidate_legal_actions() {
        this->legal_actions_cache_valid_[0] = false;
        this->legal_actions_cache_valid_[1] = false;
    }
    Env* envCopy() {
        Env* newEnv = new Env(this->problem_data_);
        newEnv->op_mapping_list = this->op_mapping_list;
        newEnv->current_node = this->current_node;
        newEnv->high_quality = this->high_quality;
        newEnv->route_cost_mode = this->route_cost_mode;
        newEnv->rollout_routing = this->rollout_routing;
        newEnv->child_lookahead = this->child_lookahead;
        newEnv->commit_fallback = this->commit_fallback;
        newEnv->frontier_guard = this->frontier_guard;
        newEnv->remainestimate = this->remainestimate;
        newEnv->backtrack_depth = this->backtrack_depth;
        newEnv->backtrack_stride = this->backtrack_stride;
        newEnv->autoB = this->autoB;
        newEnv->parameters = this->parameters;
        newEnv->current_routepe=this->current_routepe;
        newEnv->current_routepair=this->current_routepair;
        newEnv->pe_mapping_list=this->pe_mapping_list;
        newEnv->resolvedPair=this->resolvedPair;
        newEnv->alias=this->alias;
        newEnv->use_router = this->use_router;
        newEnv->router_slots = this->router_slots;
        newEnv->router_like = this->router_like;
        newEnv->router_entries = this->router_entries;
        newEnv->router_alias = this->router_alias;
        newEnv->router_parent = this->router_parent;
        newEnv->router_link_load = this->router_link_load;
        newEnv->router_route_cost = this->router_route_cost;
        newEnv->routingNodePair = this->routingNodePair;
        newEnv->routingPath = this->routingPath;
        newEnv->cgra_len = this->cgra_len;
        newEnv->upper = this->upper;
        newEnv->maxInst = this->maxInst;
        newEnv->num_nodes = this->num_nodes;
        newEnv->routing_penalty = this->routing_penalty;
        newEnv->maxFanOut = this->maxFanOut;
        newEnv->should_route = this->should_route;
        newEnv->route_mapping_list = this->route_mapping_list;
        newEnv->addedRoute = this->addedRoute;
        newEnv->useCluster = this->useCluster;
        newEnv->splits = this->splits;
        newEnv->current_II = this->current_II;
        newEnv->II = this->II;
        newEnv->legal_actions_cache_ = this->legal_actions_cache_;
        newEnv->legal_actions_cache_valid_ = this->legal_actions_cache_valid_;
        return newEnv;
    }
    StepChoice next_state(PlacementMode mode);
    StepChoice next_state();
    StepChoice next_state_mul();
    int _done_mapping();
    int _done_mapping_route();
    int envCompare(Env* a) {
        if (use_router && (a->routingPath != routingPath || a->routingNodePair != routingNodePair)) return 0;
        if (a->use_router != use_router || a->router_slots != router_slots ||
            a->router_like != router_like || a->router_entries != router_entries ||
            a->router_alias != router_alias || a->router_parent != router_parent ||
            a->router_link_load != router_link_load || a->router_route_cost != router_route_cost)
            return 0;
        if (!(a->parameters == this->parameters)) return 0;
        if (a->backtrack_depth != this->backtrack_depth) return 0;
        if (a->backtrack_stride != this->backtrack_stride) return 0;
        if (a->num_nodes != this->num_nodes) {
            return 0;
        }
        if (a->current_II != this->current_II) {
            return 0;
        }
        if (a->II != this->II) {
            return 0;
        }
        if (a->route_cost_mode != this->route_cost_mode) {
            return 0;
        }
        if (a->rollout_routing != this->rollout_routing) {
            return 0;
        }
        if (a->child_lookahead != this->child_lookahead) {
            return 0;
        }
        if (a->commit_fallback != this->commit_fallback) {
            return 0;
        }
        if (a->frontier_guard != this->frontier_guard) {
            return 0;
        }
        if (a->remainestimate != this->remainestimate) return 0;
        if (a->autoB != this->autoB) {
            return 0;
        }
        for (int i = 0; i < this->op_mapping_list.size(); i++) {
            if (this->op_mapping_list[i][1] != a->op_mapping_list[i][1]) {
                return 0;//mapping should be the same
            }
            
            
        }
        if (this->current_node != a->current_node) {
            return 0;
        }
        for (int i = 0; i < this->pe_mapping_list.size(); i++) {
            for (int j = 0; j < this->II; j++) {
                if (this->pe_mapping_list[i][j] != a->pe_mapping_list[i][j]) {
                    return 0;//occupation should be same
                }
            }
            

        }
        for (int i = 0; i < this->routingPath.size(); i++) {
            for (int j = 0; j < this->routingPath[i].size(); j++) {
                if (this->routingPath[i][j] != a->routingPath[i][j]) {
                    return 0;
                }
            }
        }
        for (int i = 0; i < this->routingNodePair.size(); i++) {
            for (int j = 0; j < this->routingNodePair[i].size(); j++) {
                if (this->routingNodePair[i][j] != a->routingNodePair[i][j]) {
                    return 0;
                }
            }
        }
        /*
        for (int i = 0; i < this->current_routepe.size(); i++) {
            if (this->current_routepe[i] != a->current_routepe[i]) {
                return 0;
            }
        }
        for (int i = 0; i < this->current_routepair.size(); i++) {
            for (int j = 0; j < this->current_routepair[i].size(); j++) {
                if (this->current_routepair[i][j] != a->current_routepair[i][j]) {
                    return 0;
                }
            }
        }
        for (int i = 0; i < this->resolvedPair.size(); i++) {
            for (int j = 0; j < this->resolvedPair[i].size(); j++) {
                if (this->resolvedPair[i][j] != a->resolvedPair[i][j]) {
                    return 0;
                }
            }
        }
        std::map<int, std::vector<int>>::iterator iter = this->alias.begin();

        while (iter != this->alias.end())
        {
            if (a->alias.find(iter->first) == a->alias.end()) {
                return 0;
            }
            if (a->alias[(iter->first)].size() != this->alias[(iter->first)].size()) {
                return 0;
            }
            for (int i = 0; i < iter->second.size(); i++) {
                if (a->alias[(iter->first)][i] != this->alias[(iter->first)][i]) {
                    return 0;
                }
            }
            ++iter;
        }*/
        
        return 1;
    }
    void test_stepNew(int action,int i,int j);
    void test_step_mul(int action, int i);
    bool dumpMapping();
    int collect_connection(int i) {
        int connections = 0;
        const std::vector<int>& tofind = this->connectionPEs[i];
        for (int ik = 0; ik < tofind.size(); ik++) {
            int s = tofind[ik];
            if (int(this->cgra_type[s][i]) < MAXPENALTY && this->pe_mapping_list[s][this->current_II] < this->upper - 1)
                connections = connections + 1;
        }
        return connections;
    }

    int _get_reward_nodij(TaskNode* t,int act);
    void _get_node_to_be_mapped() {
        this->current_node++;
        this->current_II = (this->current_II + 1) % this->II;
    }
    RouteResult Dijkstra(
        const std::vector<int>& Nodes,
        const std::vector<std::vector<double>>& Arcs,
        int source,
        int target);
    int _get_reward_mul(TaskNode* t, int act,int mmm);
    RouteResult try_dijkstra(int parent, int child, int route_weight/*, int srcLevel*/) {
        std::vector<std::vector<double>> matrixList;
        std::vector<int > available = this->_find_available_pelist(route_weight);
        std::vector<double > a;
        std::vector<int > b;
        int ave = this->num_nodes / this->cgra_len;
        int cha = this->upper - ave;
        //std::vector<int> pairs;
        //ave = 0;
        //for (int i = 0; i < this->opnodes_list.size(); i++) {
        //    if (this->opnodes_list[i]->level == srcLevel && this->opnodes_list[i]->inner == 1) {
        //        ave++;
        //    }
        //}
        //ave = ave / this->cgra_len;
        ///*for (int i = 0; i < this->opnodes_list.size(); i++) {
        //    int canF = 0;
        //    for (int j = 0; j < pairs.size(); j++) {
        //        if (this->opnodes_list[i]->level == pairs[j]) {
        //            canF = 1;
        //            break;
        //        }
        //    }
        //    if (canF == 0 && this->opnodes_list[i]->inner == 1) {
        //        
        //        pairs.push_back(this->opnodes_list[i]->level);
        //    }
        //}
        //for (int i = 0; i < this->addedRoute.size(); i++) {
        //    int canF = 0;
        //    for (int j = 0; j < pairs.size(); j++) {
        //        if (this->addedRoute[i]->level == pairs[j]) {
        //            canF = 1;
        //            break;
        //        }
        //    }
        //    if (canF == 0 && this->addedRoute[i]->inner == 1) {
        //        
        //        pairs.push_back(this->addedRoute[i]->level);
        //    }
        //}*/
        //std::vector<int> PENum;
        //for (int j = 0; j < this->cgra_len; j++) {
        //    PENum.push_back(0);
        //}
        //for (int k = 0; k < this->opnodes_list.size(); k++) {
        //    if (this->opnodes_list[k]->level == srcLevel) {
        //        if (this->op_mapping_list[k][1] != -1)
        //            PENum[this->op_mapping_list[k][1]]++;
        //    }
        //}
        //for (int k = 0; k < this->addedRoute.size(); k++) {
        //    if (this->addedRoute[k]->level == srcLevel) {
        //        if (this->route_mapping_list[k][1] != -1)
        //            PENum[this->route_mapping_list[k][1]]++;
        //    }
        //}
        for (int i = 0; i < available.size(); i++) {
            //a.clear();
            a.push_back(0);
            b.push_back(i);
        }
        for (int i = 0; i < available.size(); i++) {
            //a.clear();
            matrixList.push_back(a);
        }
        assert(available.size() == this->cgra_len);
        for (int i = 0; i < available.size(); i++) {
            //a.clear();
            if (available[i] == 0 && i != parent && i != child)
                for (int j = 0; j < available.size(); j++)
                    matrixList[i][j] = INF;
            else {
                for (int j = 0; j < available.size(); j++) {
                    if (available[j] == 0 && j != parent && j != child)
                        matrixList[i][j] = INF;
                    else {
                        if (this->route_cost_mode == RouteCostMode::Smooth) {
                            const double base_cost = double(this->cgra_type[i][j]);
                            if (base_cost >= MAXPENALTY) {
                                matrixList[i][j] = INF;
                            }
                            else if (!this->high_quality || this->upper <= 1 || j == parent || j == child) {
                                matrixList[i][j] = base_cost;
                            }
                            else {
                                const double route_penalty_lambda = 16.0;
                                const double route_barrier_power = 3.0;
                                const double capacity = double(this->upper);
                                const double current_load = double(std::max(
                                    0, this->pe_mapping_list[j][this->current_II] + 1));
                                const double projected_load = current_load + double(route_weight);
                                const double current_ratio = current_load / capacity;
                                const double projected_ratio = projected_load / capacity;
                                const double marginal_load =
                                    projected_ratio * projected_ratio - current_ratio * current_ratio;
                                const double remaining_capacity = capacity - projected_load + 1.0;
                                const double capacity_barrier = std::pow(
                                    projected_load / remaining_capacity, route_barrier_power);
                                matrixList[i][j] = base_cost
                                    + route_penalty_lambda * marginal_load
                                    + this->parameters.route_barrier_eta * capacity_barrier;
                            }
                        }
                        else {
                            if (!this->high_quality || this->upper == 1) {
                                matrixList[i][j] = double(this->cgra_type[i][j]);
                            }
                            else if(this->pe_mapping_list[j][this->current_II]<ave)
                                matrixList[i][j] = double(this->cgra_type[i][j]);
                            else if (this->pe_mapping_list[j][this->current_II] < ave+cha/2)
                                matrixList[i][j] = double(this->cgra_type[i][j]) * this->cgra_len / 2;
                            /*else if (this->pe_mapping_list[j] < ave + cha / 3 *2)
                                matrixList[i][j] = int(this->cgra_type[i][j]) * this->cgra_len * this->cgra_len;*/
                            else
                                matrixList[i][j] = double(this->cgra_type[i][j]) * this->cgra_len / 2 * this->cgra_len / 2;
                        }
                    }
                }
            }
        }
        return Dijkstra(b, matrixList, parent, child);
    }

    std::vector<std::vector<float>> qualityEstimate(int printout);
    std::vector<std::vector<float>> qualityEstimateFast();

    std::vector<int> getPEOccupation() {
        std::vector<int> k;
        for (int i = 0; i < this->pe_mapping_list.size(); i++) {
            k.push_back(0);
        }
        for (int i = 0; i < this->pe_mapping_list.size(); i++) {
            if (this->pe_mapping_list[i][this->current_II] != -1) {
                k[i] = k[i] + this->pe_mapping_list[i][this->current_II] + 1;
            }
        }
        return k;
    }

    void Cluster2Map(int splits);
};

class Node {
public:
    int visits = 1;
    double reward = 0.0;
    Env* state = nullptr;
    std::vector<Node*> children;
    std::vector<int> action;
    //std::vector<double> childrenReward;
    Node* parent = nullptr;
    int updated_node_count = 0;
        //self.traverse_history = dict()
        //self.childrenBlind = [0 for _ in range(len(self.state._find_available_pe()))]
        //self.children = [None for _ in range(self.action_n)]
    std::vector<double> rewards;// = [0 for _ in range(len(self.state._find_available_pe()))]
    std::vector<int> dones;// [0 for _ in range(len(self.state._find_available_pe()))]
    std::vector<int> children_visit_count;// = [0 for _ in range(len(self.state._find_available_pe()))]
    std::vector<int> children_completed_visit_count;// = [0 for _ in range(len(self.state._find_available_pe()))]
    std::vector<double> Q_values;// = [0 for _ in range(len(self.state._find_available_pe()))]
    int visit_count = 0;
    int visited_node_count = 0;
    int checkpoint_idx = 0;
    //self.moving_aveg_calculator = MovingAvegCalculator(window_length = 500)
    int choose_child = 0;

    explicit Node(int PENum) {
        (void)PENum;
    }

    // Takes exclusive ownership. A borrowed/tree state must be cloned with
    // envCopy() before it is passed here because rollout mutates Env in place.
    explicit Node(Env* owned_state) : state(owned_state) {
        assert(this->state != nullptr);
    }

    ~Node() {
        delete this->state;
    }

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    int add_child(Env* s, int act) {
        assert(this->action.size() == this->children.size());
        for (int i = 0; i < action.size(); i++) {
            if (this->action[i] == act) {
                return 0;
            }
        }
        this->action.push_back(act);
        Node* tmpN = new Node(s);
        tmpN->parent = this;
        this->children.push_back(tmpN);
        assert(this->action.size() == this->children.size());
        return 1;
    }

    bool has_untried_action(PlacementMode mode, const std::vector<int>* excluded = nullptr) {
        assert(this->action.size() == this->children.size());
        const AvailableActions& available = this->state->legal_actions(mode);
        if (available.status != MappingStatus::Running) {
            return false;
        }
        for (int candidate : available.actions) {
            if ((!excluded || std::find(excluded->begin(), excluded->end(), candidate) == excluded->end()) &&
                std::find(this->action.begin(), this->action.end(), candidate) == this->action.end()) {
                return true;
            }
        }
        return false;
    }

    int fully_expanded(PlacementMode mode, const std::vector<int>* excluded = nullptr) {
        return this->has_untried_action(mode, excluded) ? 0 : 1;
    }
};

struct ChildChoice {
    Node* child = nullptr;
    int action = -1;
};

struct RolloutResult {
    signed int penalty = -1;
    MappingStatus status = MappingStatus::Blocked;
};

struct SearchResult {
    bool solution_found = false;
    ChildChoice choice;
};

class MonteCarloTreeSearch {
public:
    Node* root = nullptr;
    int successFind = 0;
    Env* map = nullptr;
    // One exclusion set for the current real root, never stored per tree node.
    std::array<std::vector<int>, 2> excluded_actions;

    //MonteCarloTreeSearch(){}
    MonteCarloTreeSearch(Node* root) { this->root = root; }
    ~MonteCarloTreeSearch();
    double exploration_scalar();

    SearchResult best_action(int sim_num, int should_route, int done2);
    Node* EXPAND(Node* node, PlacementMode mode);
    ChildChoice BESTCHILD(Node* node, double myscalar,
        const std::vector<int>* preferred_actions = nullptr);
    RolloutResult DEFAULTPOLICY(Env* s, int should_route, int first_search);
    void BACKUP(Node* node, float reward) {
        float acc_reward = reward;
        while (node != nullptr) {
            node->visits += 1;
            node->reward += acc_reward;
            //acc_reward = node->reward + TREEGAMA * acc_reward;
            node = node->parent;
        }
    }

    SearchResult UCTSEARCH(int budget,Node* root,int should_route,int first_search);
    Node* TREEPOLICY(Node* node, int num_moves_lambda, int should_route, int first_search);

    int find_solution(int simulations_number, int CGRA_size, int should_route , int forget );
private:
    bool auto_b_initialized_ = false;
    double auto_b_scalar_ = 0.0;
};

#endif // !1
