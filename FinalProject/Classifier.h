#pragma once

#include <vector>
#include <cmath>
#include <limits>
#include <stdexcept>

struct LabeledPoint {
    std::vector<double> features;
    int label;
};

inline double squaredDistance(const std::vector<double>& a, const std::vector<double>& b
) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    double distance = 0.0;

    for (size_t i = 0; i < a.size(); i++) {
        double diff = a[i] - b[i];

        distance += diff * diff;
    }

    return distance;
}

inline int bruteForceClassify(const std::vector<LabeledPoint>& trainingData, const std::vector<double>& query
) {
    if (trainingData.empty()) {
        throw std::invalid_argument("Training data is empty");
    }

    double bestDistance = std::numeric_limits<double>::infinity();
    int bestLabel = -1;

    for (const auto& point : trainingData) {

        double distance = squaredDistance(point.features, query);

        if (distance < bestDistance) {
            bestDistance = distance;
            bestLabel = point.label;
        }
    }

    return bestLabel;
}