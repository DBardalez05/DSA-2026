#pragma once

#include "Classifier.h"
#include <memory>
#include <algorithm>

struct KDNode {
    LabeledPoint point;
    size_t axis;

    std::unique_ptr<KDNode> left;
    std::unique_ptr<KDNode> right;
};

inline std::unique_ptr<KDNode> buildKDTree(std::vector<LabeledPoint> points, size_t depth = 0) {
    if (points.empty()) {
        return nullptr;
    }

    size_t dimensions = points[0].features.size();

    size_t axis = depth % dimensions;

    std::sort(points.begin(), points.end(),
        [axis](const LabeledPoint& a, const LabeledPoint& b) {
            return a.features[axis] < b.features[axis];
        }
    );

    size_t middle = points.size() / 2;

    auto node = std::make_unique<KDNode>();

    node->point = points[middle];
    node->axis = axis;

    std::vector<LabeledPoint> leftPoints(
        points.begin(), points.begin() + middle
    );

    std::vector<LabeledPoint> rightPoints(
        points.begin() + middle + 1, points.end()
    );

    node->left = buildKDTree(leftPoints, depth + 1);
    node->right = buildKDTree(rightPoints, depth + 1);

    return node;
}

inline void nearestNeighborRecursive(const KDNode* node, const std::vector<double>& query, int& bestLabel, double& bestDistance) {
    if (node == nullptr) {
        return;
    }

    double distance = squaredDistance(node->point.features, query);

    if (distance < bestDistance) {
        bestDistance = distance;
        bestLabel = node->point.label;
    }

    size_t axis = node->axis;

    const KDNode* nearChild;
    const KDNode* farChild;

    if (query[axis] < node->point.features[axis]) {
        nearChild = node->left.get();
        farChild = node->right.get();
    }
    else {
        nearChild = node->right.get();
        farChild = node->left.get();
    }

    nearestNeighborRecursive(
        nearChild, query, bestLabel, bestDistance
    );

    double gap = query[axis] - node->point.features[axis];

    if (gap * gap < bestDistance) {
        nearestNeighborRecursive(
            farChild, query, bestLabel, bestDistance
        );
    }
}

inline int kdTreeClassify(const KDNode* root, const std::vector<double>& query
) {
    if (root == nullptr) {
        throw std::invalid_argument("Tree is empty");
    }

    if (query.size() != root->point.features.size()) {
        throw std::invalid_argument("Dimensions do not match");
    }

    double bestDistance = std::numeric_limits<double>::infinity();
    int bestLabel = -1;

    nearestNeighborRecursive(
        root, query, bestLabel, bestDistance
    );

    return bestLabel;
}