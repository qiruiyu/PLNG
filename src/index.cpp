#include "plng.hpp"
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <unordered_set>

namespace plng {
float distance(const Vector& a, const Vector& b) {
    float sum = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        float delta = a[i] - b[i];
        sum += delta * delta;
    }
    return sum;
}

namespace {
bool valid(const Vector& x, size_t dimension) {
    return dimension && x.size() == dimension &&
           std::all_of(x.begin(), x.end(), [](float v) { return std::isfinite(v); });
}

Id medoid(const Data& data, const List& ids) {
    Vector center(data.front().x.size());
    for (Id v : ids)
        for (size_t j = 0; j < center.size(); ++j)
            center[j] += data[v].x[j] / ids.size();
    Id best = ids.front();
    float radius = distance(center, data[best].x);
    for (Id v : ids) {
        float d = distance(center, data[v].x);
        if (d < radius) {
            best = v;
            radius = d;
        }
    }
    return best;
}

Pool greedy(const Data& data, const Graph& graph, const Vector& x, const List& labels,
            const List& seeds, size_t width) {
    Pool beam;
    std::unordered_set<Id> visited, expanded;
    auto visit = [&](Id v) {
        if (!visited.insert(v).second) return;
        const auto& row = data[v].labels;
        if (std::none_of(labels.begin(), labels.end(), [&](Id f) {
            return std::binary_search(row.begin(), row.end(), f);
        })) return;
        auto item = std::make_pair(distance(x, data[v].x), v);
        auto pos = std::lower_bound(beam.begin(), beam.end(), item);
        beam.insert(pos, item);
        if (beam.size() > width) beam.pop_back();
    };
    for (Id v : seeds) visit(v);
    while (true) {
        auto next = std::find_if(beam.begin(), beam.end(),
                                 [&](auto v) { return !expanded.count(v.second); });
        if (next == beam.end()) return beam;
        Id v = next->second;
        expanded.insert(v);
        for (Id u : graph[v]) visit(u);
    }
}

Pool candidates(const Data& data, Id source, const List& ids) {
    Pool pool;
    for (Id v : ids)
        if (source != v) pool.emplace_back(distance(data[source].x, data[v].x), v);
    return pool;
}

List vamana(const Data& data, Pool pool, size_t degree) {
    std::sort(pool.begin(), pool.end());
    pool.erase(std::unique(pool.begin(), pool.end()), pool.end());
    List result;
    for (float alpha : {1.0f, 1.2f}) {
        for (auto [radius, v] : pool) {
            if (result.size() == degree) return result;
            if (std::none_of(result.begin(), result.end(), [&](Id u) {
                return u == v || alpha * distance(data[u].x, data[v].x) < radius;
            })) result.push_back(v);
        }
    }
    return result;
}

void link(const Data& data, const Index& index, Graph& graph, const List& ids,
          size_t degree, size_t width, const Id* partition) {
    auto select = [&](Id p, Pool pool) {
        if (partition) return vamana(data, std::move(pool), degree);
        return prune(data, graph, p, std::move(pool), degree);
    };
    for (Id p : ids) {
        List labels = partition ? List{*partition} : data[p].labels;
        List seeds = graph[p];
        if (!partition) seeds.push_back(index.global);
        for (Id f : labels) seeds.push_back(index.entries.at(f));
        auto pool = greedy(data, graph, data[p].x, labels, seeds, width + 1);
        pool.erase(std::remove_if(pool.begin(), pool.end(),
                                  [p](auto v) { return v.second == p; }), pool.end());
        if (pool.size() > width) pool.resize(width);
        graph[p] = select(p, std::move(pool));
        for (Id v : graph[p]) {
            auto& row = graph[v];
            if (std::find(row.begin(), row.end(), p) == row.end()) row.push_back(p);
            if (row.size() > degree) row = select(v, candidates(data, v, row));
        }
    }
}
}

Index build(const Data& data, Method method, size_t degree, size_t width) {
    if (data.empty() || data.size() > UINT32_MAX || !degree || degree > width || width > 750)
        throw std::invalid_argument("Require data and 1 <= R <= Lc <= 750");
    List ids(data.size());
    std::iota(ids.begin(), ids.end(), Id{0});
    std::map<Id, List> groups;
    for (Id v : ids) {
        const auto& labels = data[v].labels;
        if (!valid(data[v].x, data.front().x.size()) || labels.empty() ||
            !std::is_sorted(labels.begin(), labels.end()) ||
            std::adjacent_find(labels.begin(), labels.end()) != labels.end())
            throw std::invalid_argument("Invalid vector or label list");
        for (Id f : labels) groups[f].push_back(v);
    }
    Index index{Graph(data.size()), {}, medoid(data, ids)};
    for (const auto& [f, members] : groups) index.entries[f] = medoid(data, members);
    if (method == Method::FV) {
        link(data, index, index.edges, ids, degree, width, nullptr);
    } else {
        Graph local(data.size());
        for (const auto& [f, members] : groups) {
            link(data, index, local, members, std::min<size_t>(32, degree), width, &f);
            for (Id p : members) {
                auto& row = index.edges[p];
                row.insert(row.end(), local[p].begin(), local[p].end());
                local[p].clear();
            }
        }
        for (Id p : ids) {
            auto& row = index.edges[p];
            std::sort(row.begin(), row.end());
            row.erase(std::unique(row.begin(), row.end()), row.end());
        }
        for (Id p : ids) {
            auto& row = index.edges[p];
            if (row.size() > degree)
                row = prune(data, index.edges, p, candidates(data, p, row), degree);
        }
    }
    return index;
}

List search(const Data& data, const Index& index, const Vector& query, Id label,
            size_t k, size_t width) {
    if (data.empty() || data.size() != index.edges.size() || !k || k > width ||
        !valid(query, data.front().x.size()))
        throw std::invalid_argument("Invalid query or index");
    auto entry = index.entries.find(label);
    if (entry == index.entries.end()) return {};
    auto beam = greedy(data, index.edges, query, {label}, {entry->second, index.global}, width);
    List result;
    for (auto item : beam) {
        result.push_back(item.second);
        if (result.size() == k) break;
    }
    return result;
}
}
