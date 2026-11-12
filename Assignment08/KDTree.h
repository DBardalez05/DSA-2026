
#pragma once

#include "NearestNeighbor.h"
#include <memory>
#include <algorithm>

struct KDNode {
    Point point;
    size_t axis;
    std::unique_ptr<KDNode> left;
    std::unique_ptr<KDNode> right;
};

inline std::unique_ptr<KDNode> buildKDTree(std::vector<Point> points, size_t depth = 0){
    // When there are no more points left to add
    if(points.empty()){
        return nullptr;
    }

    // We must now determine the dimension to split by depending on the sice of the point
    size_t k = points[0].size();
    // Checks if the dimensions of the first point is 0
    if(k==0){
        throw std::invalid_argument("Points can not be emmpty!");
    }
    // Goes through all the entries in Points to check that they are the right size
    for(const Point& p: points){
        if(p.size() != k){
            throw std::invalid_argument("Dimensions don't match for all points :(");
        }
    }
    // So basically this axis will tell us to sort the next level of the tree by which axis
    // As we go down the tree the axis we sort it by will switch between all k dimensions
    size_t axis = depth % k;

    // Now we will sort it by the current axis
    std::sort(points.begin(), points.end(), [axis] (const Point& a, const Point& b){
        return a[axis] < b[axis];
    });

    // Now that it is sorted we have to find the mid point
    size_t middle = points.size() / 2;

    // Make a node with this middle node we found
    auto node = std::make_unique<KDNode>();
    node -> point = points[middle];
    node -> axis = axis;

    // Rest of the points will be split into the right and left side
    std::vector<Point> leftPoints(points.begin(), points.begin() + middle);

    std::vector<Point> rightPoints(points.begin() + middle + 1, points.end());

    // Finally we build the subtrees
    node -> left = buildKDTree(leftPoints, depth + 1);
    node -> right = buildKDTree(rightPoints, depth + 1);

    return node;
}

inline void nearestNeighborRecursize(const KDNode* node, const Point& query, Point& bestPoint, double& bestDistance){
    // End if there is no more node
    if(node == nullptr){
        return;
    }
    // We then calculate the ditance from the query to teh current node we are a
    double currentDistance = euclideanDistance(node -> point, query);

    // We will update the closest point every time we find better one
    if (currentDistance < bestDistance){
        bestDistance = currentDistance;
        bestPoint = node -> point;
    }

    size_t axis = node -> axis;
    const KDNode* nearChild;
    const KDNode* farChild;
    // Compare our axis dimension from our query to the point we are on and decide which subtree to go down
    // Based on which child is closest
    if(query[axis] < node -> point[axis]){
        nearChild = node -> left.get();
        farChild = node -> right.get();
    }
    else{
        nearChild = node -> right.get();
        farChild = node -> left.get();
    }
    // We then search through the nearer subtree first
    nearestNeighborRecursize(nearChild, query, bestPoint, bestDistance);
    // We must assess if the gap from the query to the current parent node axis is smaller than best distance and
    // If so we then check the other side of the tree
    double gap = std::abs(query[axis] - (node -> point[axis]));
    if(gap < bestDistance){
        nearestNeighborRecursize(farChild, query, bestPoint, bestDistance);
    }
}

inline Point kdTreeNearestNeighbor(const KDNode* root, const Point& query){
    // Make sure root is not empty
    if (root == nullptr) {
        throw std::invalid_argument("Cannot search an empty tree :(");
    }
    // Make sure the query has the right dimensions
    if (query.size() != root -> point.size()){
        throw std::invalid_argument("Query is not the right dimensions :(");
    }
    // Initialize our closest point and distance
    Point bestPoint = root -> point;
    double bestDistance = euclideanDistance(bestPoint, query);

    // Begin searching from the root
    nearestNeighborRecursize(root, query, bestPoint, bestDistance);
    
    // Return the closest point that we found
    return bestPoint;
}