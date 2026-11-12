#include "KDTree.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    // First test we are doing is testing the euclidean distance function
    Point a = {1, 2};
    Point b = {4, 6};
    assert(std::abs(euclideanDistance(a, b) - 5.0) < 1e-9);
    std::cout << "Distance test PASSED :)\n";

    // Second test is testing nearest neighbor with backtracking for 2D values
    std::vector<Point> points2D = {{2, 4}, {5, 9}, {5.2, 4}};
    Point query2D = {4, 4};
    auto tree2D = buildKDTree(points2D);

    Point kdResult = kdTreeNearestNeighbor(tree2D.get(), query2D);
    Point bruteResult = bruteForceNearestNeighbor(points2D, query2D);
    assert(kdResult == bruteResult);
    assert(kdResult == (Point{5.2, 4}));
    std::cout << "2D backtracking test has PASSED :)\n";

    // Third test is testing nearest neighbor with 3 dimensions
    std::vector<Point> points3D = {{0, 0, 0}, {3, 4, 0}, {1, 1, 1}, {10, 10, 10}};
    Point query3D = {1.2, 1, 1};
    auto tree3D = buildKDTree(points3D);
    assert(kdTreeNearestNeighbor(tree3D.get(), query3D) == bruteForceNearestNeighbor(points3D, query3D));
    std::cout << "3D test has PASSED :)\n";

    // Fourth test is just testing that when empty tree is inputted it should throw
    bool caught = false;
    try {kdTreeNearestNeighbor(nullptr, {1, 2});}
    catch (const std::invalid_argument&) {
        caught = true;
    }
    assert(caught);
    std::cout << "Empty tree test has PASSED :)\n";

    std::cout << "\nAll tests have PASSED! :)\n";
    return 0;
}