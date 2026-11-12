
#include "KDTree.h"
#include <iostream>
#include <chrono>
#include <random>
#include <tuple>
#include <cmath>
#include <stdexcept>

// Generate random points with k dimensions
std::vector<Point> generatePoints(int numPoints, int k, std::mt19937& rng) {
    std::uniform_real_distribution<double> dist(0.0, 100.0);
    std::vector<Point> points;

    for (int i = 0; i < numPoints; i++) {
        Point p;
        for (int j = 0; j < k; j++) {
            p.push_back(dist(rng));
        }
        points.push_back(p);
    }
    return points;
}

// Return three times in millisecondsso basically 3 runs
// THe things we are returning are build time, KD search time, brute force search time
std::tuple<double, double, double> runExperiment(int k, int numPoints) {
    std::mt19937 rng(42);
    std::vector<Point> points = generatePoints(numPoints, k, rng);
    std::vector<Point> queries = generatePoints(1000, k, rng);

    // Time KD tree construction
    auto start = std::chrono::steady_clock::now();
    auto tree = buildKDTree(points);
    auto end = std::chrono::steady_clock::now();

    double buildTime = std::chrono::duration<double, std::milli>(end - start).count();

    // Record the time of 1000 KD tree searches
    double kdSum = 0;
    start = std::chrono::steady_clock::now();

    for (const Point& q : queries) {
        Point nearest = kdTreeNearestNeighbor(tree.get(), q);
        kdSum += nearest[0];
    }
    end = std::chrono::steady_clock::now();

    double kdTime = std::chrono::duration<double, std::milli>(end - start).count();
    
    // Record the time for 1000 brute force searches
    double bruteSum = 0;
    start = std::chrono::steady_clock::now();
    for (const Point& q : queries) {
        Point nearest = bruteForceNearestNeighbor(points, q);
        bruteSum += nearest[0];
    }
    end = std::chrono::steady_clock::now();

    double bruteTime = std::chrono::duration<double, std::milli>(end - start).count();

    // Little check to make sure the results were actually used
    if (std::abs(kdSum - bruteSum) > 1e-6) {
        throw std::runtime_error("Search results do not match :(");
    }

    return {buildTime, kdTime, bruteTime};
}
