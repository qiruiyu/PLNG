#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace plng {
using Id = std::uint32_t;
using List = std::vector<Id>;
using Vector = std::vector<float>;
using Graph = std::vector<List>;
using Pool = std::vector<std::pair<float, Id>>;

struct Point {
    Vector x;
    List labels;
};
using Data = std::vector<Point>;

struct Index {
    Graph edges;
    std::map<Id, Id> entries;
    Id global;
};

enum class Method { FV, SV };

float distance(const Vector& a, const Vector& b);
List prune(const Data& data, const Graph& graph, Id source, Pool pool, size_t degree);
Index build(const Data& data, Method method, size_t degree = 64, size_t width = 200);
List search(const Data& data, const Index& index, const Vector& query, Id label,
            size_t k, size_t width);
}
