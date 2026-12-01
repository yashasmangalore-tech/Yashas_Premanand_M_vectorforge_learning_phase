#pragma once
#include <map>
#include <stdexcept>
#include <vector>
#include "distance.h"

class VectorStore {
public:
    explicit VectorStore(size_t dimension) : dimension_(dimension) {
        if (dimension == 0) {
            throw std::invalid_argument("dimension must be greater than 0");
        }
    }

    void validate(const Vector& v) const {
        if (v.empty()) {
            throw std::invalid_argument("vector must not be empty");
        }
        if (v.size() != dimension_) {
            throw std::invalid_argument("vector has dimension " + std::to_string(v.size()) +
                                        " but the engine expects " + std::to_string(dimension_));
        }
    }

    void insert(int id, const Vector& v) {
        validate(v);
        data_[id] = v;
    }

    bool remove(int id) { return data_.erase(id) > 0; }
    bool contains(int id) const { return data_.count(id) > 0; }
    void clear() { data_.clear(); }
    size_t size() const { return data_.size(); }
    size_t dimension() const { return dimension_; }
    const std::map<int, Vector>& all() const { return data_; }

private:
    size_t dimension_;
    std::map<int, Vector> data_;
};
