#include "frontier_guard.h"
#include "commit_fallback.h"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
struct Fixture {
    Env env;
    std::vector<std::unique_ptr<TaskNode>> nodes;
    explicit Fixture(int count, int pes = 6) {
        env.cgra_len = pes; env.num_nodes = count;
        env.frontier_guard = env.commit_fallback = true;
        env.cgra_type.assign(pes, std::vector<int>(pes, MAXPENALTY));
        env.lspe.assign(pes, 0);
        env.pe_mapping_list.assign(pes, std::vector<int>(1, 15));
        env.op_mapping_list.assign(count, std::vector<int>(2, -1));
        env.maxInst = 15;
        for (int pe = 0; pe < pes; ++pe) env.cgra_type[pe][pe] = 1;
        for (int i = 0; i < count; ++i) {
            auto node = std::make_unique<TaskNode>();
            node->name = node->op_num = i; node->node_type = 0; node->clusterWeight = 1;
            env.opnodes_list.push_back(node.get()); nodes.push_back(std::move(node));
        }
    }
    void edge(int a, int b) { nodes[a]->child_nodes.push_back(nodes[b].get()); nodes[b]->parent_nodes.push_back(nodes[a].get()); }
    void link(int a, int b) { env.cgra_type[a][b] = 1; }
    void free(int pe, int slots = 1) { env.pe_mapping_list[pe][0] = 15 - slots; }
    void placed(int op, int pe) { env.op_mapping_list[op] = {0, pe}; }
    void ready() { env.constructConnectionPE(); }
    ariadne::frontier::Result check() { ready(); return ariadne::frontier::check(env); }
};
using ariadne::frontier::Status;
using ariadne::frontier::Reason;

void full_source_can_send() {
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.free(1); f.link(0,1);
    require(f.check().status==Status::Pass,"Full source or last-slot consumer was incorrectly blocked");
}
void full_target_can_receive() {
    Fixture f(2); f.edge(0,1); f.placed(1,0); f.free(1); f.link(1,0);
    require(f.check().status==Status::Pass,"Full placed target was incorrectly treated as a new instruction");
}
void same_pe_is_legal() {
    Fixture f(2); f.edge(0,1); f.placed(0,1); f.free(1);
    require(f.check().status==Status::Pass,"Same-PE dependency lost its free consumer slot");
}
void full_middle_is_blocked() {
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.free(3); f.link(0,2); f.link(2,3);
    const auto r=f.check(); require(r.status==Status::DeadEnd && r.reason==Reason::EmptyDomain && r.blocked_op==1,"Full new forwarding PE was allowed");
}
void full_source_alias_is_usable() {
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.env.alias[0]={2}; f.free(3); f.link(2,3);
    require(f.check().status==Status::Pass,"Full same-source alias was not usable as a BFS seed");
}
void other_values_alias_is_not_usable() {
    Fixture f(3); f.edge(0,2); f.placed(0,0); f.placed(1,1); f.env.alias[1]={2}; f.free(3); f.link(2,3);
    require(f.check().reason==Reason::EmptyDomain,"A different value's alias was borrowed");
}
void target_output_alias_is_not_an_input() {
    Fixture f(2); f.edge(0,1); f.placed(1,0); f.env.alias[1]={2}; f.free(3); f.link(3,2);
    require(f.check().reason==Reason::EmptyDomain,"Consumer output alias was used as its input target");
}
void common_domain_is_required() {
    Fixture f(3); f.edge(0,2); f.edge(1,2); f.placed(0,0); f.placed(1,1); f.free(2); f.free(3); f.link(0,2); f.link(1,3);
    require(f.check().reason==Reason::EmptyDomain,"Separate reachable PE sets were mistaken for a common placement");
}
void directed_parent_edge() {
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.free(1); f.link(1,0);
    require(f.check().reason==Reason::EmptyDomain,"Parent reachability reversed a physical edge");
}
void directed_child_edge() {
    Fixture f(2); f.edge(0,1); f.placed(1,0); f.free(1); f.link(0,1);
    require(f.check().reason==Reason::EmptyDomain,"Reverse BFS used outgoing instead of incoming edges");
}
void routing_detour_is_allowed() {
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.nodes[1]->node_type=24; f.env.lspe[3]=1;
    f.free(1); f.free(2); f.free(3); f.link(0,1); f.link(1,2); f.link(2,3);
    require(f.check().status==Status::Pass,"A legal detour was pruned by direct-neighbor logic");
}
void total_capacity() {
    Fixture f(3); f.free(1,2);
    require(f.check().reason==Reason::TotalCapacity,"Total remaining operation capacity not checked");
}
void memory_capacity() {
    Fixture f(1); f.nodes[0]->node_type=25; f.env.lspe[0]=1; f.free(1,2);
    require(f.check().reason==Reason::MemoryCapacity,"Remaining memory capacity not checked");
}
void whole_frontier_is_checked() {
    Fixture f(4); f.edge(3,1); f.placed(0,2); f.placed(3,0); f.free(4); f.free(5); f.link(0,3); f.link(3,4);
    f.env.current_node=1;
    require(f.check().blocked_op==1,"Unrelated older dependency was omitted from the frontier");
}
void high_fanout_shares_capacity() {
    Fixture f(11); f.placed(0,0); f.free(1,10); f.link(0,1);
    for(int i=1;i<11;++i)f.edge(0,i);
    const auto r=f.check();
    require(r.status==Status::Pass && r.bfs_queries==1 && r.cache_hits==9,"High fanout was capped or source BFS not cached");
}
void large_masks() {
    Fixture f(2,144); f.edge(0,1); f.placed(0,128); f.free(129); f.free(130); f.link(128,129); f.link(129,130);
    f.nodes[1]->node_type=24; f.env.lspe[130]=1;
    require(f.check().status==Status::Pass,"More than 64 PE support or cross-word reachability failed");
}
void operation_number_not_decision_order() {
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.free(1); f.link(0,1); std::swap(f.env.opnodes_list[0],f.env.opnodes_list[1]);
    const auto r=f.check(); require(r.status==Status::Pass && r.frontier_nodes==1,"Decision order was used as op_num");
}
void complete_mapping_has_no_frontier() {
    Fixture f(1); f.placed(0,0);
    const auto r=f.check(); require(r.status==Status::Pass && r.remaining_ops==0 && r.bfs_queries==0,"Complete mapping was rejected");
}
void unplaced_cycle_is_optimistic() {
    Fixture f(1); f.edge(0,0); f.free(1);
    require(f.check().status==Status::Pass,"Unplaced self-dependency was made into a placed constraint");
}
void unsupported_is_explicit() {
    Fixture f(1); f.free(1); f.ready();
    f.env.II=2; require(ariadne::frontier::check(f.env).status==Status::Unsupported,"II>1 silently passed");
    f.env.II=1; f.env.useCluster=1; require(ariadne::frontier::check(f.env).status==Status::Unsupported,"Cluster silently passed");
    f.env.useCluster=0; f.nodes[0]->clusterWeight=2; require(ariadne::frontier::check(f.env).status==Status::Unsupported,"Nonunit weights silently passed");
    f.nodes[0]->clusterWeight=1; f.env.alias[0]={1}; require(ariadne::frontier::check(f.env).status==Status::Unsupported,"Alias with an unplaced source silently passed");
}
void default_copy_and_read_only() {
    Env base; require(!base.frontier_guard,"Switch must default off");
    Fixture f(2); f.edge(0,1); f.placed(0,0); f.free(1); f.link(0,1); f.ready();
    std::unique_ptr<Env> before(f.env.envCopy()); const auto r=ariadne::frontier::check(f.env);
    require(r.status==Status::Pass && before->frontier_guard && f.env.envCompare(before.get()),"Checker mutated state or copy lost switch");
    before->frontier_guard=false; require(!f.env.envCompare(before.get()),"Env comparison ignored guard switch");
}
void guard_rejects_direct_then_routes_same_pe() {
    Fixture f(4); f.env.current_node=0; f.placed(3,0); f.edge(3,1);
    f.nodes[1]->node_type=24; f.env.lspe[2]=1; f.free(1); f.free(2,2); f.link(0,1); f.link(1,2); f.ready();
    std::unique_ptr<Env> before(f.env.envCopy()); std::mt19937 rng(1);
    const auto r=ariadne::commit::try_actions(f.env,1,PlacementMode::Direct,{{2,PlacementMode::Direct,1}},true,rng);
    require(r.state && r.action==2 && r.attempts==3 && r.rejected==2 && r.guard_checks==3 && r.guard_empty_domains==2,
        "Guard did not reject direct/routed first PE and accept second PE");
    require(r.routing_attempts==1 && r.direct_checks==2,"Direct-to-routed candidate order changed");
    require(f.env.envCompare(before.get()) && f.env.alias==before->alias,"Rejected direct trials changed the original prefix");
}
void routing_rollback_and_memory_check() {
    Fixture f(5); f.env.current_node=2; f.placed(0,0); f.placed(1,1); f.edge(0,2); f.edge(1,4);
    f.nodes[4]->node_type=24; f.env.lspe[2]=1; f.free(2); f.free(3); f.free(4,2);
    f.link(0,2); f.link(2,3); f.link(1,2); f.link(0,4); f.link(4,0); f.ready();
    std::unique_ptr<Env> before(f.env.envCopy()); std::unique_ptr<Env> routed(f.env.envCopy());
    routed->test_step_mul(3,0);
    require(routed->routing_penalty>=0 && routed->current_routepe==std::vector<int>{2} && !routed->alias.empty(),"Fixture requires successful routing with alias insertion");
    require(ariadne::frontier::check(*routed).reason==Reason::MemoryCapacity,"Post-routing memory loss was not detected");
    std::mt19937 rng(3);
    const auto r=ariadne::commit::try_actions(f.env,3,PlacementMode::Routed,{{4,PlacementMode::Routed,1}},true,rng);
    require(r.state && r.action==4 && r.mode==PlacementMode::Direct && r.guard_rejected==1 && r.guard_memory==1,"Routed guard rejection did not recover next candidate");
    require(r.state->alias.empty() && r.state->current_routepe.empty() && r.state->addedRoute.empty(),"Rejected routing or aliases leaked");
    require(f.env.envCompare(before.get()) && f.env.alias==before->alias && f.env.addedRoute==before->addedRoute,"Original prefix changed during routing rejection");
}
void exhausted_guard_preserves_prefix() {
    Fixture f(3); f.placed(2,0); f.free(1); f.free(3); f.link(0,1); f.link(1,3); f.edge(2,1);
    f.nodes[0]->node_type=24; f.env.lspe[1]=1; f.ready();
    std::unique_ptr<Env> before(f.env.envCopy()); std::mt19937 rng(2);
    const auto r=ariadne::commit::try_actions(f.env,1,PlacementMode::Direct,{},true,rng);
    require(!r.state && r.guard_rejected==2 && f.env.envCompare(before.get()),"Exhausted guard attempts changed the preserved prefix");
}
void rollout_and_expansion_do_not_call_guard() {
    Fixture f(4); f.env.current_node=2; f.placed(0,0); f.placed(1,1); f.edge(0,2);
    f.nodes[2]->node_type=f.nodes[3]->node_type=24; f.env.lspe[3]=1;
    f.free(2); f.free(3); f.free(4); f.link(0,2); f.link(2,3); f.ready(); f.env.rollout_routing=true;
    std::unique_ptr<Env> copy(f.env.envCopy()); MonteCarloTreeSearch search(new Node(new Env()));
    const auto r=search.DEFAULTPOLICY(copy.get(),0,0);
    require(r.status==MappingStatus::Blocked && copy->current_node==3 && !copy->alias.empty(),"Rollout ran real commit guard or retried");
    MonteCarloTreeSearch tree(new Node(f.env.envCopy()));
    const auto expanded=tree.EXPAND(tree.root,PlacementMode::Routed);
    require(expanded && expanded->state->current_node==3 && !expanded->state->alias.empty(),"Expansion ran the real commit guard");
}

bool simple_path(const Env& env,int at,int target,unsigned visited) {
    if(at==target)return true;
    for(int next=0;next<env.cgra_len;++next)
        if(!(visited&(1u<<next)) && env.cgra_type[at][next]<MAXPENALTY && env.pe_mapping_list[next][0]+1<env.upper &&
           simple_path(env,next,target,visited|(1u<<next)))return true;
    return false;
}
void exhaustive_small_routing_domains() {
    int checked=0;
    for(unsigned links=0;links<64;++links)for(int source_used=1;source_used<=2;++source_used)
    for(int load1=0;load1<=2;++load1)for(int load2=0;load2<=2;++load2) {
        Fixture f(2,3); f.env.upper=2; f.placed(0,0); f.edge(0,1);
        f.env.pe_mapping_list={{source_used-1},{load1-1},{load2-1}};
        unsigned bit=0;
        for(int a=0;a<3;++a)for(int b=0;b<3;++b)if(a!=b){if(links&(1u<<bit))f.link(a,b);++bit;}
        bool extension=false;
        for(int target=0;target<3;++target)
            if(f.env.pe_mapping_list[target][0]+1<2 && simple_path(f.env,0,target,1u))extension=true;
        require((f.check().status==Status::Pass)==extension,"Guard disagreed with enumerated capacity-legal simple routing completion");
        ++checked;
    }
    require(checked==1152,"Incomplete small directed graph enumeration");
}
} // namespace
int main() {
    int passed=0,failed=0;
    const auto test=[&](const char* name,void(*fn)()){
        try { fn(); ++passed; std::cout<<"PASS "<<name<<'\n'; }
        catch(const std::exception& e){++failed;std::cout<<"FAIL "<<name<<": "<<e.what()<<'\n';}
    };
    test("full source and last-slot consumer",full_source_can_send);
    test("full target endpoint",full_target_can_receive);
    test("same-PE input",same_pe_is_legal);
    test("full intermediate PE",full_middle_is_blocked);
    test("full same-source alias seed",full_source_alias_is_usable);
    test("different source alias",other_values_alias_is_not_usable);
    test("consumer output alias is not input",target_output_alias_is_not_an_input);
    test("common multi-input domain",common_domain_is_required);
    test("directed parent",directed_parent_edge);
    test("directed child",directed_child_edge);
    test("routing detour",routing_detour_is_allowed);
    test("total capacity",total_capacity);
    test("memory capacity",memory_capacity);
    test("whole frontier",whole_frontier_is_checked);
    test("high fanout and local BFS cache",high_fanout_shares_capacity);
    test("144 PE masks",large_masks);
    test("op_num after reordering",operation_number_not_decision_order);
    test("complete prefix",complete_mapping_has_no_frontier);
    test("unplaced cycle",unplaced_cycle_is_optimistic);
    test("explicit unsupported state",unsupported_is_explicit);
    test("default copy comparison and read-only",default_copy_and_read_only);
    test("guard rejection preserves Direct then Routed order",guard_rejects_direct_then_routes_same_pe);
    test("post-routing alias rollback and memory",routing_rollback_and_memory_check);
    test("exhaustion preserves prefix",exhausted_guard_preserves_prefix);
    test("rollout and expansion unchanged",rollout_and_expansion_do_not_call_guard);
    test("1152 exhaustive directed routing domains",exhaustive_small_routing_domains);
    std::cout<<"SUMMARY passed="<<passed<<" failed="<<failed<<'\n';
    return failed?1:0;
}
