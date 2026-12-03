#include "../ILPRouterMapper.h"
#include "gurobi_c++.h"
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

using ariadne::mapping::Graph;
using ariadne::mapping::Topology;
using ariadne::mapping::Edge;
using ariadne::mapping::Status;
using ariadne::ilp::Options;
namespace {
void check(bool ok,const char* message) { if (!ok) throw std::runtime_error(message); }
Graph graphOf(int count,std::vector<Edge> edges) {
    Graph g;
    for (int i=0;i<count;++i) {
        ariadne::mapping::Node n; n.original_id=i; n.opcode="add"; n.name="add"+std::to_string(i);
        g.nodes.push_back(n); g.original_ops.push_back(i);
    }
    g.edges=std::move(edges); return g;
}
Topology line(int count) {
    Topology t; t.links.assign(count,std::vector<int>(count)); t.ls_pe.assign(count,1);
    for (int p=0;p<count;++p) for (int q=0;q<count;++q)
        if (p==q || p+1==q || q+1==p) t.links[p][q]=1;
    return t;
}
ariadne::mapping::MappingResult pinned(const Graph& g,const Topology& t,Options o,std::vector<int> placement) {
    o.fixed_placement=std::move(placement);
    return ariadne::ilp::solveRouter(g,t,o).mapping;
}
// Exhaustive physical paths and placements, independent of MILP variables.
bool reference(const Graph& g,const Topology& t,const Options& o) {
    int pes=static_cast<int>(t.links.size());
    std::vector<int> placement(g.nodes.size()),operations(pes);
    std::vector<std::vector<int>> selected(g.edges.size());
    std::function<bool(std::size_t)> routes;
    routes=[&](std::size_t e) {
        if (e==g.edges.size()) {
            std::vector<std::map<int,int>> parents(g.nodes.size());
            std::vector<std::set<int>> tags(pes);
            for (std::size_t j=0;j<g.edges.size();++j) {
                auto edge=g.edges[j];
                if (t.links[placement[edge.source]][placement[edge.target]]==1) continue;
                for (std::size_t k=0;k<selected[j].size();++k) {
                    int r=selected[j][k],parent=k?selected[j][k-1]:-1;
                    auto added=parents[edge.source].emplace(r,parent);
                    if (!added.second && added.first->second!=parent) return false;
                    tags[r].insert(edge.source);
                }
            }
            return std::all_of(tags.begin(),tags.end(),[&](const auto& s){return s.size()<=static_cast<std::size_t>(o.router_slots);});
        }
        auto edge=g.edges[e]; int from=placement[edge.source],to=placement[edge.target];
        if (t.links[from][to]==1) return routes(e+1);
        std::vector<int> path{from}; std::set<int> visited{from};
        std::function<bool(int)> walk=[&](int p) {
            if (p==to) { selected[e]=path; return routes(e+1); }
            if (path.size()-1==static_cast<std::size_t>(o.max_route)) return false;
            for (int q=0;q<pes;++q) if (t.links[p][q]==1 && !visited.count(q)) {
                visited.insert(q); path.push_back(q);
                if (walk(q)) return true;
                path.pop_back(); visited.erase(q);
            }
            return false;
        };
        return walk(from);
    };
    std::function<bool(std::size_t)> place=[&](std::size_t u) {
        if (u==g.nodes.size()) return routes(0);
        for (int p=0;p<pes;++p) if (operations[p]<o.upper && (!g.nodes[u].isMemory() || t.ls_pe[p])) {
            ++operations[p]; placement[u]=p;
            if (place(u+1)) return true;
            --operations[p];
        }
        return false;
    };
    return place(0);
}
}
int main() {
    try {
        Options o; o.router_slots=2; o.upper=2; o.max_route=3; o.time_limit_seconds=10;
        auto t=line(4);
        auto g=graphOf(8,{{0,1,0}});
        std::vector<int> fixed{0,3,0,1,1,2,2,3};
        auto r=pinned(g,t,o,fixed);
        check(r.status==Status::sat,"Full intermediate PEs must allow router forwarding");
        check(r.paths[0]==std::vector<int>({0,4,5,6,7,3}),"Router path ABI mismatch");
        check(r.resource_load==std::vector<int>({2,2,2,2}),"Router forwarding consumed a PE instruction");
        check(r.router_load==std::vector<int>({1,1,1,1}),"Injection/ejection tags must count");
        o.max_route=2;
        check(pinned(g,t,o,fixed).status==Status::unsat,"Must enforce the whole path hop bound");
        o.max_route=3; o.upper=3;
        check(pinned(graphOf(6,{{0,3,0},{1,4,0},{2,5,0}}),t,o,{0,0,0,3,3,3}).status==Status::unsat,
              "Distinct source tags must exceed router capacity");
        r=pinned(graphOf(4,{{0,1,0},{0,2,0},{0,3,0}}),t,o,{0,3,3,2});
        check(r.status==Status::sat && r.router_load==std::vector<int>({1,1,1,1}),"Multicast must share source tags");
        r=pinned(graphOf(2,{{0,1,0}}),t,o,{0,1});
        check(r.status==Status::sat && r.paths[0]==std::vector<int>({0,1}) && r.routing_cost==0,
              "Fixed PE delivery must not consume router tags");
        g=graphOf(1,{}); g.nodes[0].opcode="load"; t.ls_pe={0,0,0,1};
        check(pinned(g,t,o,{0}).status==Status::unsat,"Memory operation must remain on LS PEs");
        check(pinned(g,t,o,{3}).status==Status::sat,"Legal memory placement rejected");
        t=line(4); t.links={{1,1,1,0},{0,1,0,1},{0,0,1,1},{0,0,0,1}};
        g=graphOf(3,{{0,1,0},{0,2,0}}); r=pinned(g,t,o,{0,3,3});
        check(r.status==Status::sat,"Diamond tree must be feasible");
        r.paths={{0,4,5,7,3},{0,4,6,7,3}};
        bool rejected=false;
        try { ariadne::mapping::validateMapping(g,t,o,r); }
        catch (const std::runtime_error& e) { rejected=std::string(e.what()).find("two parents")!=std::string::npos; }
        check(rejected,"Assembler graft must be rejected");
        int cases=0; o.upper=1;
        for (int mask=0;mask<64;++mask) {
            Topology small; small.links.assign(3,std::vector<int>(3)); small.ls_pe.assign(3,1); int bit=0;
            for (int p=0;p<3;++p) for (int q=0;q<3;++q) small.links[p][q]=p==q?1:((mask>>bit++)&1);
            for (const auto& edges:std::vector<std::vector<Edge>>{{{0,1,0},{0,2,0}},{{0,1,0},{1,2,0},{2,0,0}},{{0,2,0},{1,2,0}}})
                for (int hops:{1,2}) {
                    o.max_route=hops; auto problem=graphOf(3,edges);
                    check((ariadne::ilp::solveRouter(problem,small,o).mapping.status==Status::sat)==reference(problem,small,o),
                          "ILP differs from exhaustive physical routing reference"); ++cases;
                }
        }
        for (int kind:{1,2}) {
            auto physical=ariadne::mapping::makeRouterTopology(36,12,kind);
            for (int p=0;p<36;++p) check(std::count(physical.links[p].begin(),physical.links[p].end(),1)==(kind==1?9:5),
                                       "Four/eight wrapping topology mismatch");
            o.upper=16; o.max_route=3; o.router_slots=16;
            auto result=pinned(graphOf(3,{{0,1,0},{0,2,0}}),physical,o,{0,8,13});
            check(result.status==Status::sat,"Physical four/eight router mapping failed");
        }
        std::cout<<"PASS: PE/router capacity, source tags, multicast, hop bounds, ABI, LS, graft rejection\n"
                 <<"PASS: "<<cases<<" exhaustive directed topology/DFG cases and four/eight physical mapping\n";
        return 0;
    } catch (const GRBException& e) { std::cerr<<"Gurobi error: "<<e.getMessage()<<'\n'; return 1; }
    catch (const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<'\n'; return 1; }
}
