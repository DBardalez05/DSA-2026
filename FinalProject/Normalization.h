#pragma once

#include <vector>
#include <stdexcept>

// Store the min and max values of each feature
struct FeatureRanges {
    std::vector<double> minimums;
    std::vector<double> maximums;
};

// Find the range of each feature using only the training data
inline FeatureRanges calculateFeatureRanges(const std::vector<std::vector<double>>& trainingData) {
    if (trainingData.empty() || trainingData[0].empty()) {
        throw std::invalid_argument("Training data is empty");
    }

    size_t dimensions = trainingData[0].size();
    FeatureRanges ranges;

    // Start with the values from the first training point
    ranges.minimums = trainingData[0];
    ranges.maximums = trainingData[0];

    // Go through every training point and update the min and max of each feature
    for (const auto& point : trainingData) {
        if (point.size() != dimensions) {
            throw std::invalid_argument("Dimensions do not match");
        }

        for (size_t i = 0; i < dimensions; i++) {
            if (point[i] < ranges.minimums[i]) {
                ranges.minimums[i] = point[i];
            }
            if (point[i] > ranges.maximums[i]) {
                ranges.maximums[i] = point[i];
            }
        }
    }

    return ranges;
}

// Normalize the features so that larger values don't dominate the distance calculation
inline std::vector<double> normalizeFeatures(const std::vector<double>& point, const FeatureRanges& ranges) {
    if (point.size() != ranges.minimums.size() || point.size() != ranges.maximums.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    std::vector<double> normalized;

    for (size_t i = 0; i < point.size(); i++) {
        double range = ranges.maximums[i] - ranges.minimums[i];

        // Avoid dividing by zero if the min and max are the same
        if (range == 0) {
            normalized.push_back(0.0);
        }
        else {
            // Scale the value based on the range of that feature
            normalized.push_back((point[i] - ranges.minimums[i]) / range);
        }
    }

    return normalized;
}