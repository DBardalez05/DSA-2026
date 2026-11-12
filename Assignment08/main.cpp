
#include <iostream>
#include <tuple>
#include <iomanip>
#include <vector>

// This is the function implemented in benchmark.cpp
std::tuple<double, double, double> runExperiment(int k, int numPoints);

int main() {
    // Test with different dimensions and dataset sizes
    std::vector<int> dimensions = {2, 3, 5};
    std::vector<int> sizes = {10, 100, 1000, 10000};

    std::cout << std::fixed << std::setprecision(3);

    std::cout << "K\tPoints\tBuild(ms)\tKD(ms)\tBrute(ms)\n";

    for (int k : dimensions) {
        for (int n : sizes) {

            auto [buildTime, kdTime, bruteTime] = runExperiment(k, n);

            std::cout << k << "\t"
                      << n << "\t"
                      << buildTime << "\t\t"
                      << kdTime << "\t"
                      << bruteTime << "\n";
        }
    }

    return 0;
}
