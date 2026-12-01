#pragma once
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "distance.h"
#include "search.h"
#include "vector_store.h"
#include "wal.h"

class Engine {
public:
    Engine(size_t dimension,
           const std::string& logPath,
           std::unique_ptr<DistanceMetric> metric,
           std::unique_ptr<SearchStrategy> strategy)
        : store_(dimension),
          log_(logPath),
          metric_(std::move(metric)),
          strategy_(std::move(strategy)) {}

    void insert(int id, const Vector& v) {
        store_.validate(v);
        log_.logInsert(id, v);
        store_.insert(id, v);
    }

    bool remove(int id) {
        if (!store_.contains(id)) {
            return false;
        }
        log_.logDelete(id);
        store_.remove(id);
        return true;
    }

    std::vector<SearchResult> search(const Vector& query, size_t k) const {
        return strategy_->search(store_, query, k, *metric_, visitCallback_);
    }

    void recover() {
        store_.clear();
        for (const LogRecord& rec : log_.readAll()) {
            if (rec.op == OpType::Insert) {
                store_.insert(rec.id, rec.vec);
            } else {
                store_.remove(rec.id);
            }
        }
    }

    void setMetric(std::unique_ptr<DistanceMetric> metric) { metric_ = std::move(metric); }
    std::string metricName() const { return metric_->name(); }
    void setVisitCallback(VisitCallback cb) { visitCallback_ = std::move(cb); }
    size_t size() const { return store_.size(); }
    const std::map<int, Vector>& allVectors() const { return store_.all(); }

private:
    VectorStore store_;
    WriteAheadLog log_;
    std::unique_ptr<DistanceMetric> metric_;
    std::unique_ptr<SearchStrategy> strategy_;
    VisitCallback visitCallback_;
};