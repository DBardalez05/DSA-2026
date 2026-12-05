#pragma once

#include <vector>
#include <limits>
#include <stdexcept>

struct FeatureRanges {
    std::vector<double> minimums;
    std::vector<double> maximums;
};

inline FeatureRanges calculateFeatureRanges(
    const std::vector<std::vector<double>>& trainingData
) {
    if (trainingData.empty() || trainingData[0].empty()) {
        throw std::invalid_argument("Training data is empty");
    }

    size_t dimensions = trainingData[0].size();

    FeatureRanges ranges;

    ranges.minimums = trainingData[0];
    ranges.maximums = trainingData[0];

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

inline std::vector<double> normalizeFeatures(const std::vector<double>& point, const FeatureRanges& ranges) {
    if (point.size() != ranges.minimums.size() || point.size() != ranges.maximums.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    std::vector<double> normalized;

    for (size_t i = 0; i < point.size(); i++) {

        double range = ranges.maximums[i] - ranges.minimums[i];

        if (range == 0) {
            normalized.push_back(0.0);
        }
        else {
            double value = (point[i] - ranges.minimums[i]) / range;

            normalized.push_back(value);
        }
    }

    return normalized;
}