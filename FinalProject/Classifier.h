#pragma once

#include <vector>
#include <limits>
#include <stdexcept>

// Label of 0 means healthy and 1 means faulty
struct LabeledPoint {
    std::vector<double> features;
    int label;
};

// Calculate the squared distance between two points
inline double squaredDistance(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    double distance = 0.0;

    // No need to take the square root since we are only comparing distances
    for (size_t i = 0; i < a.size(); i++) {
        double diff = a[i] - b[i];
        distance += diff * diff;
    }

    return distance;
}

// Go through every training point to find the closest one
inline int bruteForceClassify(const std::vector<LabeledPoint>& trainingData, const std::vector<double>& query) {
    if (trainingData.empty()) {
        throw std::invalid_argument("Training data is empty");
    }

    double bestDistance = std::numeric_limits<double>::infinity();
    int bestLabel = -1;

    for (const auto& point : trainingData) {
        double distance = squaredDistance(point.features, query);

        // Update the distance and label if we find a closer point
        if (distance < bestDistance) {
            bestDistance = distance;
            bestLabel = point.label;
        }
    }

    // Return the label of the closest training point
    return bestLabel;
}