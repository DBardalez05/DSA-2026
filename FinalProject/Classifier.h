#pragma once

#include <vector>
#include <limits>
#include <stdexcept>
#include <queue>
#include <utility>
#include <map>

// Label of 0 means healthy and 1 means faulty
struct LabeledPoint {
    std::vector<double> features;
    int label;
};

// Store the squared distance and label of each neighbor
using NeighborHeap = std::priority_queue<std::pair<double, int>>;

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

// Keep track of the K closest points we have found so far
inline void addNeighbor(NeighborHeap& neighbors, double distance, int label, size_t k) {
    std::pair<double, int> candidate = {distance, label};

    // Keep adding points until the heap is full
    if (neighbors.size() < k) {
        neighbors.push(candidate);
    }
    // Replace the farthest neighbor if we find a better one
    else if (candidate < neighbors.top()) {
        neighbors.pop();
        neighbors.push(candidate);
    }
}

// Find which label appears the most among the K closest points
inline int majorityLabel(NeighborHeap& neighbors) {
    std::map<int, int> votes;

    // Count how many times each label appears
    while (!neighbors.empty()) {
        int label = neighbors.top().second;
        votes[label]++;
        neighbors.pop();
    }

    int bestLabel = -1;
    int bestVotes = 0;

    // Find the label with the most votes
    for (const auto& entry : votes) {
        if (entry.second > bestVotes) {
            bestLabel = entry.first;
            bestVotes = entry.second;
        }
    }

    return bestLabel;
}

// Find the K closest training points using brute force
inline int bruteForceKNN(const std::vector<LabeledPoint>& trainingData,
                         const std::vector<double>& query, size_t k) {
    if (trainingData.empty()) {
        throw std::invalid_argument("Training data is empty");
    }

    if (k == 0 || k > trainingData.size()) {
        throw std::invalid_argument("Invalid K value");
    }

    NeighborHeap neighbors;

    // Calculate the distance to every training point
    for (const auto& point : trainingData) {
        double distance = squaredDistance(point.features, query);
        addNeighbor(neighbors, distance, point.label, k);
    }

    // Return the label with the most votes
    return majorityLabel(neighbors);
}