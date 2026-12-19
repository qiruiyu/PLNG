#include "plng.hpp"
#include <limits>
#include <unordered_map>

namespace plng {
namespace {
struct Slot {
    Id label;
    float ratio = 0;
    bool relayed = false;
};

struct Column {
    std::vector<Slot> slots;
    bool selected = false;
    bool reachable = false;

    bool occluded(float alpha) const {
        return std::all_of(slots.begin(), slots.end(),
                           [alpha](const Slot& s) { return s.ratio > alpha; });
    }
};

bool carries(const Point& point, Id label) {
    return std::binary_search(point.labels.begin(), point.labels.end(), label);
}
}

List prune(const Data& data, const Graph& graph, Id source, Pool pool, size_t degree) {
    std::sort(pool.begin(), pool.end());
    pool.erase(std::unique(pool.begin(), pool.end()), pool.end());
    if (pool.size() > 750) pool.resize(750);
    std::unordered_map<Id, size_t> position;
    std::vector<Column> columns(pool.size());
    for (size_t t = 0; t < pool.size(); ++t) {
        Id id = pool[t].second;
        if (id == source) continue;
        for (Id label : data[source].labels)
            if (carries(data[id], label)) columns[t].slots.push_back({label});
        if (!columns[t].slots.empty()) position.emplace(id, t);
    }

    auto apply_witness = [&](size_t w) {
        const auto& witness = data[pool[w].second];
        for (size_t t = w + 1; t < pool.size(); ++t) {
            auto& target = columns[t];
            if (target.selected || target.reachable || target.occluded(1.2f)) continue;
            if (pool[w].first >= pool[t].first) continue;
            float d = distance(witness.x, data[pool[t].second].x);
            float ratio = d == 0 ? std::numeric_limits<float>::max() : pool[t].first / d;
            for (auto& slot : target.slots)
                if (carries(witness, slot.label)) slot.ratio = std::max(slot.ratio, ratio);
        }
    };

    auto relay = [&](Id first) {
        for (Id id : graph[first]) {
            auto found = position.find(id);
            if (found == position.end()) continue;
            auto& target = columns[found->second];
            if (target.selected || target.reachable) continue;
            for (auto& slot : target.slots)
                slot.relayed |= carries(data[first], slot.label);
            target.reachable = std::all_of(target.slots.begin(), target.slots.end(),
                                            [](const Slot& s) { return s.relayed; });
            if (target.reachable) apply_witness(found->second);
        }
    };

    List result;
    for (float alpha : {1.0f, 1.2f}) {
        for (size_t i = 0; i < pool.size() && result.size() < degree; ++i) {
            auto& col = columns[i];
            if (col.selected || col.reachable || col.occluded(alpha)) continue;
            col.selected = true;
            result.push_back(pool[i].second);
            relay(pool[i].second);
            apply_witness(i);
        }
    }
    return result;
}
}
