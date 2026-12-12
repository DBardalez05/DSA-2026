#pragma once

#include "Classifier.h"
#include <memory>
#include <algorithm>

// Each node stores the features, label, and splitting axis
struct KDNode {
    LabeledPoint point;
    size_t axis;
    std::unique_ptr<KDNode> left;
    std::unique_ptr<KDNode> right;
};

// Build the KD tree using the labeled training points
inline std::unique_ptr<KDNode> buildKDTree(std::vector<LabeledPoint> points, size_t depth = 0) {
    if (points.empty()) {
        return nullptr;
    }

    // Alternate between features depending on the depth
    size_t dimensions = points[0].features.size();
    size_t axis = depth % dimensions;

    // Sort the points based on the current feature
    std::sort(points.begin(), points.end(),
        [axis](const LabeledPoint& a, const LabeledPoint& b) {
            return a.features[axis] < b.features[axis];
        }
    );

    // Use the middle point as the current node
    size_t middle = points.size() / 2;
    auto node = std::make_unique<KDNode>();
    node->point = points[middle];
    node->axis = axis;

    // Split the remaining points into the left and right sides
    std::vector<LabeledPoint> leftPoints(points.begin(), points.begin() + middle);
    std::vector<LabeledPoint> rightPoints(points.begin() + middle + 1, points.end());

    node->left = buildKDTree(leftPoints, depth + 1);
    node->right = buildKDTree(rightPoints, depth + 1);

    return node;
}

// Recursively search the tree for the closest training point
inline void nearestNeighborRecursive(const KDNode* node, const std::vector<double>& query,
                                     int& bestLabel, double& bestDistance) {
    if (node == nullptr) {
        return;
    }

    // Update the best distance and label if we find a closer point
    double distance = squaredDistance(node->point.features, query);
    if (distance < bestDistance) {
        bestDistance = distance;
        bestLabel = node->point.label;
    }
    size_t axis = node->axis;
    const KDNode* nearChild;
    const KDNode* farChild;

    // Determine which side of the splitting plane the query is on
    if (query[axis] < node->point.features[axis]) {
        nearChild = node->left.get();
        farChild = node->right.get();
    }
    else {
        nearChild = node->right.get();
        farChild = node->left.get();
    }
    // Search the closer side first
    nearestNeighborRecursive(nearChild, query, bestLabel, bestDistance);
    double gap = query[axis] - node->point.features[axis];

    // Square the gap since we are using squared distances and check the other side if it could contain a closer point
    if (gap * gap < bestDistance) {
        nearestNeighborRecursive(farChild, query, bestLabel, bestDistance);
    }
}

// Return the label of the closest point in the KD tree
inline int kdTreeClassify(const KDNode* root, const std::vector<double>& query) {
    if (root == nullptr) {
        throw std::invalid_argument("Tree is empty");
    }

    if (query.size() != root->point.features.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    double bestDistance = std::numeric_limits<double>::infinity();
    int bestLabel = -1;
    nearestNeighborRecursive(root, query, bestLabel, bestDistance);
    return bestLabel;
}

// Recursively search the KD tree for the K closest points
inline void knnRecursive(const KDNode* node, const std::vector<double>& query,
                         NeighborHeap& neighbors, size_t k, size_t* visited = nullptr) {
    if (node == nullptr) {
        return;
    }
    // Count each node examined during the search
    if (visited != nullptr) {
        (*visited)++;
    }
    // Calculate the distance and check if the point belongs in our heap
    double distance = squaredDistance(node->point.features, query);
    addNeighbor(neighbors, distance, node->point.label, k);

    size_t axis = node->axis;
    const KDNode* nearChild;
    const KDNode* farChild;
    // Determine which side of the tree we should search first
    if (query[axis] < node->point.features[axis]) {
        nearChild = node->left.get();
        farChild = node->right.get();
    }
    else {
        nearChild = node->right.get();
        farChild = node->left.get();
    }

    knnRecursive(nearChild, query, neighbors, k, visited);

    double gap = query[axis] - node->point.features[axis];

    // Check the other side if the heap isnt full or we could find a better neighbor
    if (neighbors.size() < k || gap * gap <= neighbors.top().first) {
        knnRecursive(farChild, query, neighbors, k, visited);
    }
}

// Find the K closest points and return the label with the most votes
inline int kdTreeKNN(const KDNode* root, const std::vector<double>& query, size_t k, size_t* visited = nullptr) {
    if (root == nullptr) {
        throw std::invalid_argument("Tree is empty");
    }

    if (query.size() != root->point.features.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    if (k == 0) {
        throw std::invalid_argument("Invalid K value");
    }

    NeighborHeap neighbors;

    // Search through the tree and fill the heap
    knnRecursive(root, query, neighbors, k, visited);

    if (neighbors.size() < k) {
        throw std::invalid_argument("K exceeds the number of training points");
    }

    return majorityLabel(neighbors);
}