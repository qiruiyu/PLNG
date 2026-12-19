#include "plng.hpp"
#include <stdexcept>

using namespace plng;

void check(bool ok) {
    if (!ok) throw std::runtime_error("PLNG invariant violated");
}

int main() {
    Data data = {{{0,0},{1,2}}, {{0,1},{1}}, {{0,-1},{2}},
                 {{3,0},{1,2}}, {{4,0},{1,2}}, {{1,0},{3}}};
    Pool pool = {{16,4},{9,3},{1,1},{1,2},{1,5},{0,0},{1,2}};
    Graph graph(data.size());
    graph[1] = {3};
    check(prune(data, graph, 0, pool, 4) == List({1,2,3}));
    graph[2] = {3};
    check(prune(data, graph, 0, pool, 4) == List({1,2}));
    graph[3] = {4};
    data[4].x = {-4,0};
    check(prune(data, graph, 0, pool, 4) == List({1,2,4}));
    Data gate = {{{0},{1,2}},{{1},{1}},{{2},{1,2}},{{1.5f},{2}}};
    check(prune(gate, Graph(4), 0, {{1,1},{4,2}}, 3) == List({1,2}));
    check(prune(gate, Graph(4), 0, {{1,1},{4,2},{2.25f,3}}, 3) == List({1,3}));
    for (Id f = 3; f < 90; ++f) gate[0].labels.push_back(f);
    gate[2].labels.push_back(89);
    check(prune(gate, Graph(4), 0, {{1,1},{4,2},{2.25f,3}}, 3) == List({1,3,2}));
    for (auto method : {Method::FV, Method::SV}) {
        auto index = build(data, method, 3, 6);
        check(search(data, index, {1,0}, 3, 3, 6) == List{5});
        check(search(data, index, {1,0}, 9, 3, 6).empty());
        check(search(data, index, {3,0}, 2, 1, 6) == List{3});
        auto bounded = build(data, method, 1, 6);
        for (Id v = 0; v < data.size(); ++v) {
            const auto& row = bounded.edges[v];
            check(row.size() <= 1);
            for (Id u : row) check(u != v && u < data.size() && u != 5);
        }
    }
}
