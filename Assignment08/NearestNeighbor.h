
#pragma once

#include <vector>
#include <cmath>
#include <stdexcept>
#include <limits>

using Point = std::vector<double>;


inline double euclideanDistance(const Point& a, const Point& b){
    double first_term{};
    double second_term{};
    double processed_term{};
    // Calculate the distance
    // First check if both vectors are the samse size or else we can't calculate the euclidean distance
    if (a.size() != b.size()){
        throw std::invalid_argument("Vectors used don't have the same size :(");
    }
    // As I go through all of the terms in the vector I add the differences squared for each dimension
    for(size_t i = 0;  i < a.size(); i++){
        first_term = a[i];
        second_term = b[i];
        processed_term = processed_term + std::pow((first_term-second_term),2);
    }
    // Return the square root of all of the squared differences added to get the final euclidean distance
    return std::sqrt(processed_term);
}

inline Point bruteForceNearestNeighbor(const std::vector<Point>& points,const Point& query) {
    // First check if both paramters are empty in order to throw error
    if (points.empty() || query.empty()){
        throw std::invalid_argument("One of the parameters is empty :(");
    }
    // Make the closest distance start at infinity so that we only have to chack if the new distance is smaller than previous
    double closest_distance = std::numeric_limits<double>::infinity();
    size_t index{};
    // For every point in the points vector we compare it to the query since that is the point that we are trying to get the closest to
    for (size_t i = 0; i < points.size(); i++){
        double temp = euclideanDistance(points[i], query);
        if(temp < closest_distance){
            closest_distance = temp;
            index = i;
        }
    }
    return points[index];
}
