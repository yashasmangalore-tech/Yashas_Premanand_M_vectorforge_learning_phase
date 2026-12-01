#pragma once
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
using Vector = std::vector<double>;

class DistanceMetric {
public:
    virtual ~DistanceMetric() = default;
    virtual double distance(const Vector& a, const Vector& b) const = 0;
    virtual std::string name() const = 0;

protected:
    static void checkInputs(const Vector& a, const Vector& b) {
        if (a.empty() || b.empty()) {
            throw std::invalid_argument("vectors must not be empty");
        }
        if (a.size() != b.size()) {
            throw std::invalid_argument("vectors must have the same dimension");
        }
    }

    static double dotProduct(const Vector& a, const Vector& b) {
        double sum = 0.0;
        for (size_t i = 0; i < a.size(); ++i) {
            sum += a[i] * b[i];
        }
        return sum;
    }
};

class L2Distance : public DistanceMetric {
public:
    double distance(const Vector& a, const Vector& b) const override {
        checkInputs(a, b);
        double sum = 0.0;
        for (size_t i = 0; i < a.size(); ++i) {
            double diff = a[i] - b[i];
            sum += diff * diff;
        }
        return std::sqrt(sum);
    }
    std::string name() const override { return "l2"; }
};

class CosineDistance : public DistanceMetric {
public:
    double distance(const Vector& a, const Vector& b) const override {
        checkInputs(a, b);
        double normA = std::sqrt(dotProduct(a, a));
        double normB = std::sqrt(dotProduct(b, b));
        if (normA == 0.0 || normB == 0.0) {
            throw std::invalid_argument("cosine distance is undefined for a zero vector");
        }
        return 1.0 - dotProduct(a, b) / (normA * normB);
    }
    std::string name() const override { return "cosine"; }
};

class DotProductDistance : public DistanceMetric {
public:
    double distance(const Vector& a, const Vector& b) const override {
        checkInputs(a, b);
        return -dotProduct(a, b);
    }
    std::string name() const override { return "dot"; }
};

//    Manhattan (L1) distance:  |a1-b1| + |a2-b2| + ...
//    Like walking along city blocks: you add up the distance travelled along
//    each axis instead of cutting diagonally (which is what L2 measures).
class ManhattanDistance : public DistanceMetric {
public:
    double distance(const Vector& a, const Vector& b) const override {
        checkInputs(a, b);
        double sum = 0.0;
        for (size_t i = 0; i < a.size(); ++i) {
            sum += std::fabs(a[i] - b[i]);
        }
        return sum;
    }
    std::string name() const override { return "manhattan"; }
};

inline std::unique_ptr<DistanceMetric> makeMetric(const std::string& name) {
    if (name == "l2") return std::make_unique<L2Distance>();
    if (name == "cosine") return std::make_unique<CosineDistance>();
    if (name == "dot") return std::make_unique<DotProductDistance>();
    if (name == "manhattan") return std::make_unique<ManhattanDistance>();
    throw std::invalid_argument("unknown metric '" + name +
                                "' (use l2, cosine, dot or manhattan)");
}