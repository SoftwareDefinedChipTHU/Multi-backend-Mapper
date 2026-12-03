#include "backtrack.h"
#include "parallel_mcts_v2.h"
#include <iostream>
#include <sstream>
#include <set>
#include <stdexcept>

namespace {
using ariadne::backtrack::History;
using ariadne::commit::AttemptedAction;
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }

std::unique_ptr<Env> fixture(int count=2, int pes=4, int upper=1) {
    auto env=std::make_unique<Env>();
    env->cgra_len=pes;env->num_nodes=count;env->upper=upper;env->maxInst=-1;
    env->commit_fallback=true;env->route_cost_mode=RouteCostMode::Smooth;
    env->cgra_type.assign(pes,std::vector<int>(pes,MAXPENALTY));
    env->lspe.assign(pes,0);
    env->pe_mapping_list.assign(pes,std::vector<int>(1,-1));
    env->op_mapping_list.assign(count,std::vector<int>(2,-1));
    env->parse_file="backtrack_fixture.dot";
    for(int pe=0;pe<pes;++pe)env->cgra_type[pe][pe]=1;
    for(int i=0;i<count;++i){
        auto* node=new TaskNode();node->name=node->op_num=i;node->clusterWeight=1;
        node->node_type=0;node->level=i;node->inner=0;node->depth=0;
        env->opnodes_list.push_back(node);env->oriop.push_back(i);env->immop.push_back(i);env->finalop.push_back(i);
    }
    env->adoptTaskGraphNodes(env->opnodes_list);
    env->constructConnectionPE();return env;
}
std::unique_ptr<Env> trap(int depth,int pes=4) {
    auto env=fixture(2,pes);env->backtrack_depth=depth;
    env->lspe[0]=env->lspe[1]=env->lspe[3]=1;
    if(pes>=9)for(int pe:{2,4,6})env->lspe[pe]=1;
    env->opnodes_list[0]->node_type=env->opnodes_list[1]->node_type=24;
    env->opnodes_list[0]->child_nodes.push_back(env->opnodes_list[1]);
    env->opnodes_list[1]->parent_nodes.push_back(env->opnodes_list[0]);
    env->opnodes_list[0]->total_unique_edges=env->opnodes_list[1]->total_unique_edges=1;
    env->cgra_type[1][3]=env->cgra_type[3][1]=1;
    env->constructConnectionPE();return env;
}
std::unique_ptr<Env> delayed_trap(int depth,int pes=4) {
    auto env=fixture(16,pes,16);env->backtrack_depth=depth;env->backtrack_stride=16;
    env->lspe[1]=env->lspe[3]=1;env->opnodes_list[15]->node_type=24;
    env->opnodes_list[0]->child_nodes.push_back(env->opnodes_list[15]);
    env->opnodes_list[15]->parent_nodes.push_back(env->opnodes_list[0]);
    for(auto* op:env->opnodes_list)op->total_unique_edges=1;
    env->cgra_type[1][3]=env->cgra_type[3][1]=1;env->constructConnectionPE();return env;
}
std::pair<int,std::string> serial(int depth,bool strided=false) {
    auto env=strided?delayed_trap(depth):trap(depth);
    MonteCarloTreeSearch search(new Node(env.release()));
    // An already evaluated bad root choice beats other root scores. One
    // simulation cannot repair that score; rollback must change the prefix.
    for(int pe:{0,1,3}){
        auto* state=search.root->state->envCopy();state->test_stepNew(pe,0,1);
        search.root->add_child(state,pe);
        search.root->children.back()->reward=pe==0?1.0e9f:-1.0e9f;
    }
    std::ostringstream output;auto* old=std::cout.rdbuf(output.rdbuf());
    int result=0;
    try{result=search.find_solution(1,4,0,1);}catch(...){std::cout.rdbuf(old);throw;}
    std::cout.rdbuf(old);return {result,output.str()};
}
void default_and_clone(){
    Env initial;require(initial.backtrack_depth==0,"Default must be off");
    require(initial.backtrack_stride==1,"Default stride must preserve every commit");
    auto env=trap(16);auto copy=std::unique_ptr<Env>(env->envCopy());
    require(copy->backtrack_depth==16 && env->envCompare(copy.get()),"Clone lost depth");
    copy->backtrack_depth=8;require(!env->envCompare(copy.get()),"State comparison ignored depth");
    env->backtrack_stride=4;copy.reset(env->envCopy());
    require(copy->backtrack_stride==4 && env->envCompare(copy.get()),"Clone lost stride");
    copy->backtrack_stride=1;require(!env->envCompare(copy.get()),"State comparison ignored stride");
    History off(0);off.remember(*env);require(!off.tried() && off.size()==0 && !off.restore(0),"Disabled history retained state");
}
void negative(){bool thrown=false;try{History bad(-1);}catch(const std::invalid_argument&){thrown=true;}require(thrown,"Negative accepted");}
void retention_bound(){
    auto env=fixture(6,4,16);History history(2);
    for(int i=0;i<4;++i){history.tried()->push_back({0,PlacementMode::Direct});history.remember(*env);env->test_stepNew(0,0,1);}
    require(history.size()==2 && history.peak_snapshots==2 && history.evicted==2,"History exceeded/ignored its bound");
    auto first=history.restore(4);require(first && first->current_node==3 && history.size()==1,"Wrong newest checkpoint");
    require(history.attempts().size()==1 && history.attempts()[0].action==0,"Tried actions not restored");
    auto second=history.restore(3);require(second && second->current_node==2,"Wrong older checkpoint");
    require(!history.restore(2),"Evicted early prefix was restored");
    require(history.peak_container_bytes>0,"Snapshot memory not recorded");
}
void prefix_specific_attempts(){
    auto env=fixture(3,4,4);History history(2);
    history.tried()->push_back({0,PlacementMode::Direct});history.remember(*env);
    env->test_stepNew(0,0,1);
    require(history.attempts().empty(),"Attempts leaked to child prefix");
    history.tried()->push_back({1,PlacementMode::Direct});history.remember(*env);
    env->test_stepNew(1,0,1);
    auto restored=history.restore(2);
    require(restored && restored->current_node==1 && history.attempts()[0].action==1,"Child prefix record wrong");
    restored=history.restore(1);
    require(restored && restored->current_node==0 && history.attempts()[0].action==0,"Parent prefix record wrong");
}
void routing_alias_restore(){
    auto env=fixture(3,4,4);
    for(int i=0;i<3;++i)env->cgra_type[i][i+1]=env->cgra_type[i+1][i]=1;
    for(int i=0;i<2;++i){env->opnodes_list[i]->child_nodes.push_back(env->opnodes_list[i+1]);env->opnodes_list[i+1]->parent_nodes.push_back(env->opnodes_list[i]);}
    env->constructConnectionPE();env->test_stepNew(0,0,1);env->test_step_mul(2,0);
    require(env->current_routepe.size()==1 && env->alias[0]==std::vector<int>{1},"Fixture has no alias");
    auto original=std::unique_ptr<Env>(env->envCopy());History history(1);
    history.tried()->push_back({3,PlacementMode::Direct});history.remember(*env);
    env->test_step_mul(0,0);env->alias[0].push_back(3);env->pe_mapping_list[1][0]++;
    auto restored=history.restore(env->current_node);
    require(restored && restored->op_mapping_list==original->op_mapping_list && restored->pe_mapping_list==original->pe_mapping_list,"Placement/occupancy not rolled back");
    require(restored->alias==original->alias && restored->routingPath==original->routingPath && restored->routingNodePair==original->routingNodePair && restored->current_routepe==original->current_routepe && restored->route_mapping_list==original->route_mapping_list,"Route/alias ledger not rolled back");
    require(&restored->cgra_type==&original->cgra_type && restored->addedRoute[0]==original->addedRoute[0],"Immutable data unnecessarily duplicated");
}
void mode_aware_retry(){
    auto env=trap(1);std::mt19937 random(1);std::vector<AttemptedAction> tried{{0,PlacementMode::Direct}};
    auto next=ariadne::commit::try_actions(*env,0,PlacementMode::Direct,{{1,PlacementMode::Direct,100}},true,random,&tried);
    require(next.state && ariadne::commit::was_tried(tried,0,PlacementMode::Routed),"Same-PE Routed retry was omitted");
    require(std::count_if(tried.begin(),tried.end(),[](const AttemptedAction& x){return x.action==0&&x.mode==PlacementMode::Direct;})==1,"Failed branch was retried");
}
void finite_candidates(){
    auto env=fixture(1);env->lspe[0]=env->lspe[1]=env->lspe[3]=1;env->opnodes_list[0]->node_type=24;env->invalidate_legal_actions();
    std::mt19937 random(1);std::vector<AttemptedAction> tried;int accepted=0;
    for(int i=0;i<7;++i){auto r=ariadne::commit::try_actions(*env,0,PlacementMode::Direct,{},true,random,&tried);if(r.state)++accepted;else require(r.attempts==0,"Exhaustion retried old actions");}
    require(accepted==6 && tried.size()==6,"Did not exhaust all PE/mode alternatives exactly once");
    std::set<std::pair<int,int>> unique;for(const auto& x:tried)unique.insert({x.action,x.mode==PlacementMode::Routed});
    require(unique.size()==6,"Duplicate candidate record");
}
void root_exclusion_only(){
    auto env=fixture(2);env->lspe[0]=env->lspe[1]=env->lspe[3]=1;
    for(auto* op:env->opnodes_list)op->node_type=24;env->invalidate_legal_actions();
    MonteCarloTreeSearch search(new Node(env.release()));search.excluded_actions[0]={0,3};
    auto* child=search.EXPAND(search.root,PlacementMode::Direct);
    require(child && search.root->action.back()==1 && search.root->fully_expanded(PlacementMode::Direct,&search.excluded_actions[0]),"Root exclusion ignored");
    auto* descendant=search.EXPAND(child,PlacementMode::Direct);
    require(descendant && (child->action.back()==0||child->action.back()==3),"Root exclusion leaked to future decisions");
}
void skip_exhausted_checkpoints(){
    auto env=fixture(3,4,4);History history(3);
    history.tried()->push_back({0,PlacementMode::Direct});history.remember(*env);env->test_stepNew(0,0,1);
    for(int pe=0;pe<4;++pe){history.tried()->push_back({pe,PlacementMode::Direct});history.tried()->push_back({pe,PlacementMode::Routed});}
    history.remember(*env);env->test_stepNew(1,0,1);
    auto restored=history.restore(2);
    require(restored && restored->current_node==0 && history.skipped_exhausted==1 && history.max_rewind==2,"Exhausted checkpoint was not skipped");
}
void serial_integration(){
    const auto off=serial(0),on=serial(1);
    std::cout << "serial off=" << off.first << " on=" << on.first << '\n' << on.second;
    require(off.first==0 && on.first==1,"Backtracking did not repair the biased first placement");
    require(on.second.find("[backtrack] from=1 to=0")!=std::string::npos && on.second.find("validation success!")!=std::string::npos,"Serial restore/native validation missing");
}
void parallel_recovery(bool strided){
    bool recovered=false;
    for(unsigned seed=1;seed<=16 && !recovered;++seed){
        ariadne::parallel::ParallelMctsOptions options;
        options.worker_count=2;options.max_in_flight=2;options.max_in_flight_configured=true;options.search_attempts=1;options.seed=seed;
        ariadne::parallel::detail::ParallelMctsEngine engine(strided?delayed_trap(8,9):trap(1,9),options,2);
        std::ostringstream output;auto* old=std::cout.rdbuf(output.rdbuf());int result=0;
        try{result=engine.find_solution(2,9,0,1);}catch(...){std::cout.rdbuf(old);throw;}
        std::cout.rdbuf(old);
        const std::string restored=strided?"[backtrack] from=15 to=0":"[backtrack] from=1 to=0";
        if(output.str().find(restored)!=std::string::npos)
            std::cout << "parallel seed=" << seed << " result=" << result << '\n' << output.str();
        recovered=result==1 && output.str().find(restored)!=std::string::npos;
    }
    require(recovered,"Parallel coordinator did not restore and validate a real prefix");
}
void parallel_integration(){parallel_recovery(false);}
void large_array(){
    auto env=fixture(3,144,16);History history(1);
    history.tried()->push_back({129,PlacementMode::Direct});history.remember(*env);env->test_stepNew(129,0,1);
    auto restored=history.restore(1);require(restored && restored->cgra_len==144 && restored->pe_mapping_list[129][0]==-1,"Large-array snapshot lost state");
}
void invalid_stride(){
    for(int stride:{0,-1}){
        bool thrown=false;try{History bad(16,stride);}catch(const std::invalid_argument&){thrown=true;}
        require(thrown,"Nonpositive stride accepted");
    }
}
void sampled_retention(){
    auto env=fixture(70,4,32);History history(16,4);
    for(int i=0;i<68;++i){
        history.tried()->push_back({i%4,PlacementMode::Direct});history.remember(*env);
        require(history.attempts().empty(),"Skipped commit leaked tried actions");
        env->test_stepNew(i%4,0,1);
    }
    require(history.size()==16 && history.saved==17 && history.evicted==1 && history.skipped_commits==51,
            "N=16 stride=4 did not retain sixteen sampled checkpoints");
    for(int position=64;position>=4;position-=4){
        auto restored=history.restore(position+4);
        require(restored && restored->current_node==position,"Wrong sampled checkpoint position");
        require(history.attempts().size()==1 && history.attempts()[0].action==0,
                "Intermediate candidate records contaminated checkpoint");
    }
    require(!history.restore(4),"Evicted starting checkpoint was restored");
}
void disabled_stride(){
    auto env=fixture(6,4,16);History history(0,4);
    for(int i=0;i<4;++i){history.remember(*env);env->test_stepNew(0,0,1);}
    require(history.size()==0 && history.saved==0 && history.skipped_commits==0 && !history.tried() && !history.restore(4),
            "Stride alone enabled history or tracking");
}
void sampled_eight_sixteen(){
    auto env=fixture(150,4,64);History history(8,16);
    for(int i=0;i<144;++i){history.tried()->push_back({i%4,PlacementMode::Direct});history.remember(*env);env->test_stepNew(i%4,0,1);}
    require(history.size()==8 && history.saved==9 && history.evicted==1 && history.skipped_commits==135,
            "N=8 stride=16 retained the wrong number of checkpoints");
    for(int position=128;position>=16;position-=16){
        auto restored=history.restore(position+16);
        require(restored && restored->current_node==position && history.attempts().size()==1,
                "N=8 stride=16 did not restore the sampled prefix");
    }
    require(!history.restore(16),"N=8 stride=16 retained an evicted checkpoint");
}
void stride_one_equivalence(){
    auto env=fixture(5,4,16);History original(3),explicit_one(3,1);
    for(int i=0;i<4;++i){
        original.tried()->push_back({i%4,PlacementMode::Direct});explicit_one.tried()->push_back({i%4,PlacementMode::Direct});
        original.remember(*env);explicit_one.remember(*env);env->test_stepNew(i%4,0,1);
    }
    for(int position=3;position>=1;--position){
        auto a=original.restore(position+1),b=explicit_one.restore(position+1);
        require(a && b && a->envCompare(b.get()) && a->current_node==position,"Explicit stride 1 changed restoration");
        require(original.attempts()[0].action==explicit_one.attempts()[0].action,"Stride 1 changed exclusions");
    }
    require(original.saved==explicit_one.saved && original.evicted==explicit_one.evicted && explicit_one.skipped_commits==0,
            "Stride 1 changed retention policy");
}
void nonzero_origin(){
    auto env=fixture(12,4,16);env->test_stepNew(0,0,1);env->test_stepNew(0,0,1);History history(2,4);
    for(int i=2;i<10;++i){history.tried()->push_back({i%4,PlacementMode::Direct});history.remember(*env);env->test_stepNew(i%4,0,1);}
    auto a=history.restore(10),b=history.restore(6);
    require(a && b && a->current_node==6 && b->current_node==2,"Stride ignored initial partial prefix");
}
void retry_grid(){
    auto env=fixture(12,4,16);History history(3,4);
    for(int i=0;i<8;++i){history.tried()->push_back({0,PlacementMode::Direct});history.remember(*env);env->test_stepNew(0,0,1);}
    env=history.restore(8);require(env && env->current_node==4,"Fixture did not restore four steps");
    history.tried()->push_back({1,PlacementMode::Direct});history.remember(*env);env->test_stepNew(1,0,1);
    for(int i=5;i<=8;++i){history.tried()->push_back({2,PlacementMode::Direct});history.remember(*env);env->test_stepNew(2,0,1);}
    auto first=history.restore(9);require(first && first->current_node==8,"Retry shifted checkpoint grid");
    auto second=history.restore(8);
    require(second && second->current_node==4 && history.attempts().size()==2,"Retry lost checkpoint-specific attempted branches");
    require(history.attempts()[0].action==0 && history.attempts()[1].action==1,"Retry history belongs to a different prefix");
}
void strided_routing_restore(){
    auto env=fixture(6,4,8);
    for(int i=0;i<3;++i)env->cgra_type[i][i+1]=env->cgra_type[i+1][i]=1;
    for(int i=0;i<5;++i){env->opnodes_list[i]->child_nodes.push_back(env->opnodes_list[i+1]);env->opnodes_list[i+1]->parent_nodes.push_back(env->opnodes_list[i]);}
    env->constructConnectionPE();env->test_stepNew(0,0,1);env->test_step_mul(2,0);
    auto original=std::unique_ptr<Env>(env->envCopy());History history(1,4);
    for(int pe:{0,3,1}){history.tried()->push_back({pe,PlacementMode::Routed});history.remember(*env);env->test_step_mul(pe,0);}
    require(env->current_node==5 && history.saved==1 && history.skipped_commits==2,"Multi-route fixture failed");
    auto restored=history.restore(5);
    require(restored && restored->current_node==2 && restored->alias==original->alias && restored->addedRoute==original->addedRoute &&
            restored->pe_mapping_list==original->pe_mapping_list && restored->op_mapping_list==original->op_mapping_list &&
            restored->routingPath==original->routingPath && restored->routingNodePair==original->routingNodePair &&
            restored->current_routepair==original->current_routepair && restored->resolvedPair==original->resolvedPair &&
            restored->current_routepe==original->current_routepe && restored->route_mapping_list==original->route_mapping_list &&
            restored->routing_penalty==original->routing_penalty && restored->maxInst==original->maxInst,
            "Skipped intermediate routing/alias/capacity was not fully undone");
}
void strided_serial(){
    const auto off=serial(0,true),on=serial(8,true);
    std::cout<<"strided serial off="<<off.first<<" on="<<on.first<<'\n'<<on.second;
    require(off.first==0 && on.first==1 && on.second.find("[backtrack] from=15 to=0")!=std::string::npos &&
            on.second.find("validation success!")!=std::string::npos,"Strided serial did not undo multiple real commits");
}
void strided_parallel(){parallel_recovery(true);}
}
int main(){
    int passed=0,failed=0;
    const auto test=[&](const char* name,void(*fn)()){try{fn();++passed;std::cout<<"PASS "<<name<<'\n';}catch(const std::exception& e){++failed;std::cerr<<"FAIL "<<name<<": "<<e.what()<<'\n';}};
    test("default and cloning",default_and_clone);test("negative depth",negative);
    test("snapshot retention bound",retention_bound);test("prefix-specific tried actions",prefix_specific_attempts);
    test("routing and alias rollback",routing_alias_restore);test("Direct/Routed retry identity",mode_aware_retry);
    test("finite candidate exhaustion",finite_candidates);test("root-only exclusions",root_exclusion_only);
    test("skip exhausted prefixes",skip_exhausted_checkpoints);test("serial real rollback",serial_integration);
    test("parallel real rollback after drain",parallel_integration);test("144 PE snapshot",large_array);
    test("nonpositive stride rejected",invalid_stride);test("16 checkpoints with stride 4",sampled_retention);
    test("stride alone remains disabled",disabled_stride);test("stride 1 equivalent",stride_one_equivalence);
    test("8 checkpoints with stride 16",sampled_eight_sixteen);
    test("nonzero checkpoint origin",nonzero_origin);test("retry preserves stride grid",retry_grid);
    test("strided routing alias rollback",strided_routing_restore);test("strided serial skips commits",strided_serial);
    test("strided parallel skips commits",strided_parallel);
    std::cout<<"SUMMARY passed="<<passed<<" failed="<<failed<<'\n';return failed?1:0;
}
