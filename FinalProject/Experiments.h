#pragma once
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <random>
#include <vector>
#include <cmath>
#include "Dataset.h"
#include "LabeledKDTree.h"

using Clock = std::chrono::steady_clock;

struct BenchmarkResult {
    size_t correct;
    double averageTime;
};

// Run either classifier and measure its average time
template <typename Classify>
BenchmarkResult benchmark(const std::vector<LabeledPoint>& testingData, const Classify& classify, int trials) {
    size_t correct = 0;
    auto start = Clock::now();
    for (int trial = 0; trial < trials; trial++) {
        for (const auto& point : testingData) {
            if (classify(point.features) == point.label) {
                correct++;
            }
        }
    }
    double elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    return {correct, elapsed / trials};
}

// Measure the tree construction separately from searching
inline std::unique_ptr<KDNode> buildTimedTree(const std::vector<LabeledPoint>& trainingData, double& buildTime) {
    auto start = Clock::now();
    auto root = buildKDTree(trainingData);
    buildTime = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    return root;
}

// Run the original validation experiment and print the confusion matrix
inline void runBaseline(const Dataset& data, const KDNode* root, double buildTime,
                        size_t k, int trials) {
    const auto& trainingData = data.trainingData;
    const auto& testingData = data.testingData;
    // Set up both classifiers using the same K value
    auto bruteClassify = [&trainingData, k](const std::vector<double>& features) {
        return bruteForceKNN(trainingData, features, k);
    };

    auto kdClassify = [root, k](const std::vector<double>& features) {
        return kdTreeKNN(root, features, k);
    };

    auto brute = benchmark(testingData, bruteClassify, 1);
    auto kd = benchmark(testingData, kdClassify, 1);
    double bruteAccuracy = 100.0 * brute.correct / testingData.size();
    double kdAccuracy = 100.0 * kd.correct / testingData.size();

    // Generate the confusion matrix and compare both classifiers
    std::vector<std::vector<int>> confusion(4, std::vector<int>(4, 0));
    size_t disagreements = 0;

    for (const auto& point : testingData) {
        int prediction = bruteClassify(point.features);
        int kdPrediction = kdClassify(point.features);

        // The row basically represents the actual label and column the predicted label
        confusion[point.label][prediction]++;
        if (prediction != kdPrediction) {
            disagreements++;
        }
    }

    // Repeat both runs
    auto bruteBenchmark = benchmark(testingData, bruteClassify, trials);
    auto kdBenchmark = benchmark(testingData, kdClassify, trials);

    // Print classification results which is the confusion matrix and runtime comparison
    std::cout << "\n===== Classification Results =====\n"
              << "Training points: " << trainingData.size() << "\n"
              << "Testing points: " << testingData.size() << "\n"
              << "K value: " << k << "\n"
              << "\nBrute Force:\n"
              << "Correct predictions: " << brute.correct << "\n"
              << "Accuracy: " << bruteAccuracy << "%\n"
              << "Runtime: " << brute.averageTime << " ms\n"
              << "\nKD Tree:\n"
              << "Correct predictions: " << kd.correct << "\n"
              << "Accuracy: " << kdAccuracy << "%\n"
              << "Build time: " << buildTime << " ms\n"
              << "Search runtime: " << kd.averageTime << " ms\n";
    if (kd.averageTime > 0) {
        std::cout << "\nSearch speedup: " << brute.averageTime / kd.averageTime << "x\n";
    }

    std::cout << "\n===== Confusion Matrix =====\n";
    std::cout << "Actual/Predicted\t0\t1\t2\t3\n";

    for (size_t i = 0; i < confusion.size(); i++) {
        std::cout << i << "\t\t";
        for (int count : confusion[i]) {
            std::cout << count << "\t";
        }
        std::cout << "\n";
    }

    std::cout << "\n===== Classifier Verification =====\n"
              << "Prediction disagreements: " << disagreements << "\n"
              << "Prediction agreement: "
              << 100.0 * (testingData.size() - disagreements) / testingData.size() << "%\n";

    std::cout << "\n===== Runtime Benchmark =====\n"
              << "Trials: " << trials << "\n"
              << "Average brute-force runtime: " << bruteBenchmark.averageTime << " ms\n"
              << "Average KD-tree runtime: " << kdBenchmark.averageTime << " ms\n";
    if (kdBenchmark.averageTime > 0) {
        std::cout << "Average speedup: " << bruteBenchmark.averageTime / kdBenchmark.averageTime << "x\n";
    }
    std::cout << "Brute-force correct total: " << bruteBenchmark.correct << "\n"
              << "KD-tree correct total: " << kdBenchmark.correct << "\n";
}
// Reuse the same benchmark for each of our three experiments
inline void compareSearch(const std::vector<LabeledPoint>& trainingData, const std::vector<LabeledPoint>& testingData, const KDNode* root, size_t k, int trials, double buildTime = -1, bool verify = false) {
    auto bruteSearch = [&trainingData, k](const std::vector<double>& features) {
        return bruteForceKNN(trainingData, features, k);
    };
    auto kdSearch = [root, k](const std::vector<double>& features) {
        return kdTreeKNN(root, features, k);
    };

    auto bruteResult = benchmark(testingData, bruteSearch, trials);
    auto kdResult = benchmark(testingData, kdSearch, trials);
    double totalPredictions = double(trials) * testingData.size();

    size_t disagreements = 0;
    if (verify) {
        for (const auto& point : testingData) {
            if (bruteSearch(point.features) != kdSearch(point.features)) {
                disagreements++;
            }
        }
    }

    std::cout << "Brute force accuracy: " << 100.0 * bruteResult.correct / totalPredictions << "%\n"
              << "KD tree accuracy: " << 100.0 * kdResult.correct / totalPredictions << "%\n"
              << "Brute force runtime: " << bruteResult.averageTime << " ms\n"
              << "KD tree runtime: " << kdResult.averageTime << " ms\n";
    if (buildTime >= 0) {
        std::cout << "KD tree build time: " << buildTime << " ms\n";
    }
    if (kdResult.averageTime > 0) {
        std::cout << "Speedup: " << bruteResult.averageTime / kdResult.averageTime << "x\n";
    }
    if (verify) {
        std::cout << "Prediction disagreements: " << disagreements << "\n";
    }

    // Count the node visits separately
    size_t totalVisited = 0;

    for (const auto& point : testingData) {
        kdTreeKNN(root, point.features, k, &totalVisited);
    }

    double averageVisited = double(totalVisited) / testingData.size();
    double prunedPercentage = 100.0 * (1.0 - averageVisited / trainingData.size());

    std::cout << "Average brute-force points examined: "
            << trainingData.size() << "\n"
            << "Average KD-tree nodes visited: "
            << averageVisited << "\n"
            << "Points skipped: "
            << prunedPercentage << "%\n";
}

// Compare both classifiers with different numbers of neighbors
inline void runKExperiment(const Dataset& data, const KDNode* root, int trials) {
    std::cout << "\n===== K Value Experiment =====\n";
    for (size_t k : {1, 3, 5, 7, 11}) {
        std::cout << "\nK = " << k << "\n";
        compareSearch(data.trainingData, data.testingData, root, k, trials);
    }
}

// Compare both classifiers as the number of training points increases
inline void runSizeExperiment(const Dataset& data, size_t k, int trials) {
    std::vector<std::vector<LabeledPoint>> pointsByLabel(4);
    for (const auto& point : data.trainingData) {
        pointsByLabel[point.label].push_back(point);
    }

    // Shuffle each label using the same seed so we can repeat the experiment
    std::mt19937 generator(42);
    for (auto& group : pointsByLabel) {
        std::shuffle(group.begin(), group.end(), generator);
    }

    std::cout << "\n===== Dataset Size Experiment =====\n";
    for (size_t datasetSize : {16, 32, 64, 128, 256, 512, 708}) {
        std::vector<LabeledPoint> subset;
        size_t pointsPerLabel = datasetSize / 4;

        // Take the same number of points from each label
        for (const auto& group : pointsByLabel) {
            if (group.size() < pointsPerLabel) {
                throw std::invalid_argument("Not enough training points for the requested size");
            }
        }
        for (size_t i = 0; i < pointsPerLabel; i++) {
            for (const auto& group : pointsByLabel) {
                subset.push_back(group[i]);
            }
        }

        double buildTime;
        auto root = buildTimedTree(subset, buildTime);
        std::cout << "\nTraining points: " << subset.size() << "\n";
        compareSearch(subset, data.testingData, root.get(), k, trials, buildTime);
    }
}

// Change the number of frequency bands while keeping K and the recordings the same
inline void runDimensionExperiment(const std::vector<Recording>& recordings, size_t windowSize, double sampleRate, size_t k, int trials) {
    std::cout << "\n===== Dimensionality Experiment =====\n";
    for (size_t bandCount : {0, 2, 4, 8, 16}) {
        // Extract and normalize the new features before building the tree
        auto data = loadDataset(recordings, windowSize, sampleRate, bandCount);
        double buildTime;
        auto root = buildTimedTree(data.trainingData, buildTime);

        std::cout << "\nDimensions: " << bandCount + 2 << "\n"
                  << "Frequency bands: " << bandCount << "\n";
        compareSearch(data.trainingData, data.testingData, root.get(), k, trials, buildTime, true);
    }

}

// Add Gaussian noise based on the desired signal-to-noise ratio
inline void addGaussianNoise(std::vector<double>& samples, double snr, std::mt19937& generator) {
    double signalRMS = calculateRMS(samples);

    // Calculate the standard deviation of the added noise
    double noiseRMS = signalRMS * std::pow(10.0, -snr / 20.0);

    std::normal_distribution<double> noise(0.0, noiseRMS);
    for (auto& sample : samples) {
        sample += noise(generator);
    }
}

// Compare classification performance under different noise levels
inline void runNoiseExperiment(const std::vector<Recording>& recordings, size_t windowSize, double sampleRate, size_t k, int trials) {
    // Use our final two dimensional classifier configuration
    const size_t bandCount = 0;

    auto data = loadDataset(recordings, windowSize, sampleRate, bandCount);
    auto root = buildKDTree(data.trainingData);
    std::cout << "\n===== Noise Robustness Experiment =====\n";

    // Benchmark the original signal without added noise
    std::cout << "\nNo added noise\n";
    compareSearch(data.trainingData, data.testingData, root.get(), k, trials, -1, true);

    // Test progressively stronger noise
    for (double snr : {30.0, 20.0, 10.0, 0.0}) {

        std::vector<LabeledPoint> noisyTestingData;
        std::mt19937 generator(42);

        for (const auto& recording : recordings) {

            // Only add noise to the validation recordings
            if (recording.load != 1) {
                continue;
            }
            auto samples = loadCSV("data/processed/" + recording.filename + ".csv");

            addGaussianNoise(samples, snr, generator);
            auto features = extractWindowFeatures(samples, windowSize, sampleRate, bandCount);

            // Normalize using the original clean training ranges
            for (const auto& point : features) {
                noisyTestingData.push_back({normalizeFeatures(point, data.ranges),recording.label});
            }
        }

        std::cout << "\nSNR: " << snr << " dB\n";

        compareSearch(data.trainingData, noisyTestingData,
                      root.get(), k, trials, -1, true);
    }
}
