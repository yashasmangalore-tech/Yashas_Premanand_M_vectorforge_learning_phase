#pragma once
#include <algorithm>
#include <functional>
#include <vector>
#include "distance.h"
#include "vector_store.h"

struct SearchResult {
    int id;
    double distance;
};
using VisitCallback = std::function<void(int id, double distance)>;

class SearchStrategy {
public:
    virtual ~SearchStrategy() = default;

    virtual std::vector<SearchResult> search(const VectorStore& store,
                                             const Vector& query,
                                             size_t k,
                                             const DistanceMetric& metric,
                                             const VisitCallback& onVisit) const = 0;
};

class BruteForceSearch : public SearchStrategy {
public:
    std::vector<SearchResult> search(const VectorStore& store,
                                     const Vector& query,
                                     size_t k,
                                     const DistanceMetric& metric,
                                     const VisitCallback& onVisit) const override {
        store.validate(query);

        std::vector<SearchResult> results;
        if (k == 0 || store.size() == 0) {
            return results;
        }

        // Step 1: measure the distance to every stored vector
        for (const auto& entry : store.all()) {
            int id = entry.first;
            const Vector& stored = entry.second;
            double d = metric.distance(query, stored);
            results.push_back({id, d});
            if (onVisit) {
                onVisit(id, d);
            }
        }

        // Step 2: if k is bigger than what we have, just return everything
        if (k > results.size()) {
            k = results.size();
        }

        // Step 3: sort only the first k places (smallest distance first)
        // If two distances are equal, the smaller ID wins, so results are always in the same order
        std::partial_sort(results.begin(), results.begin() + k, results.end(),
                          [](const SearchResult& x, const SearchResult& y) {
                              if (x.distance != y.distance) return x.distance < y.distance;
                              return x.id < y.id;
                          });

        results.resize(k);  // throw away the rest
        return results;
    }
};
