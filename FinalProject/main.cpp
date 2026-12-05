#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <chrono>
#include <algorithm>
#include "SignalProcessing.h"
#include "Normalization.h"
#include "Classifier.h"
#include "LabeledKDTree.h"

using Clock = std::chrono::steady_clock;

// Read the accelerometer samples from a CSV file.
std::vector<double> loadCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filename);
    }

    std::vector<double> samples;
    double value;
    while (file >> value) {
        samples.push_back(value);
    }
    return samples;
}

// Print the RMS and window counts for a pair of recordings.
void printRMSComparison(const std::vector<double>& normal,
                        const std::vector<double>& faulty,
                        size_t windowSize) {
    std::cout << "Normal samples: " << normal.size() << "\n"
              << "Faulty samples: " << faulty.size() << "\n"
              << "Normal RMS: " << calculateRMS(normal) << "\n"
              << "Faulty RMS: " << calculateRMS(faulty) << "\n"
              << "Normal windows: " << normal.size() / windowSize << "\n"
              << "Faulty windows: " << faulty.size() / windowSize << "\n";
}

// Save the 0 HP window RMS values for the Python plotting script.
void saveWindowRMS(const std::vector<double>& normalWindows,
                   const std::vector<double>& faultyWindows) {
    std::ofstream output("data/processed/window_rms.csv");
    if (!output.is_open()) {
        throw std::runtime_error("Could not create output CSV");
    }

    size_t count = std::min(normalWindows.size(), faultyWindows.size());
    output << "Window,Normal_RMS,Faulty_RMS\n";
    for (size_t i = 0; i < count; i++) {
        output << i + 1 << "," << normalWindows[i] << "," << faultyWindows[i] << "\n";
    }
}

// Normalize the features and attach the healthy or faulty label.
void addLabeledPoints(std::vector<LabeledPoint>& dataset,
                      const std::vector<std::vector<double>>& features,
                      const FeatureRanges& ranges, int label) {
    for (const auto& point : features) {
        dataset.push_back({normalizeFeatures(point, ranges), label});
    }
}

struct BenchmarkResult {
    size_t correct;
    double averageTime;
};

// Run either classifier and measure its average time per full testing pass.
template <typename Classify>
BenchmarkResult benchmark(const std::vector<LabeledPoint>& testingData,
                          const Classify& classify, int trials) {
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

int main() {
    const size_t windowSize = 4096;
    const double sampleRate = 48000;
    const int trials = 1000;

    // Load the 0 HP training and 1 HP testing recordings.
    auto normal = loadCSV("data/processed/normal.csv");
    auto faulty = loadCSV("data/processed/faulty.csv");
    auto normal1HP = loadCSV("data/processed/normal_1hp.csv");
    auto faulty1HP = loadCSV("data/processed/faulty_1hp.csv");

    // Compare RMS values and export the original Check-in 1 graph data.
    std::cout << "===== 0 HP Comparison =====\n";
    printRMSComparison(normal, faulty, windowSize);
    std::cout << "\n===== 1 HP Comparison =====\n";
    printRMSComparison(normal1HP, faulty1HP, windowSize);

    auto normalWindows = calculateWindowRMS(normal, windowSize);
    auto faultyWindows = calculateWindowRMS(faulty, windowSize);
    size_t count = std::min({size_t(10), normalWindows.size(), faultyWindows.size()});
    std::cout << "\n0 HP Window RMS Comparison:\n";
    for (size_t i = 0; i < count; i++) {
        std::cout << "Window " << i + 1 << " | Normal: " << normalWindows[i]
                  << " | Faulty: " << faultyWindows[i] << "\n";
    }
    saveWindowRMS(normalWindows, faultyWindows);

    // Extract RMS, peak frequency and frequency-band energy from each window.
    auto normalTrain = extractWindowFeatures(normal, windowSize, sampleRate);
    auto faultyTrain = extractWindowFeatures(faulty, windowSize, sampleRate);
    auto normalTest = extractWindowFeatures(normal1HP, windowSize, sampleRate);
    auto faultyTest = extractWindowFeatures(faulty1HP, windowSize, sampleRate);

    // Calculate normalization ranges using only the training data.
    auto trainingFeatures = normalTrain;
    trainingFeatures.insert(trainingFeatures.end(), faultyTrain.begin(), faultyTrain.end());
    FeatureRanges ranges = calculateFeatureRanges(trainingFeatures);

    // Normalize and label both datasets: 0 = healthy, 1 = faulty.
    std::vector<LabeledPoint> trainingData, testingData;
    addLabeledPoints(trainingData, normalTrain, ranges, 0);
    addLabeledPoints(trainingData, faultyTrain, ranges, 1);
    addLabeledPoints(testingData, normalTest, ranges, 0);
    addLabeledPoints(testingData, faultyTest, ranges, 1);
    if (testingData.empty()) {
        throw std::runtime_error("Testing data is empty");
    }

    // Build the KD tree and measure its construction time separately.
    auto buildStart = Clock::now();
    auto root = buildKDTree(trainingData);
    double buildTime = std::chrono::duration<double, std::milli>(Clock::now() - buildStart).count();

    // Set up both classifiers and measure their initial accuracy and runtime.
    auto bruteClassify = [&trainingData](const std::vector<double>& features) {
        return bruteForceClassify(trainingData, features);
    };
    auto kdClassify = [&root](const std::vector<double>& features) {
        return kdTreeClassify(root.get(), features);
    };

    auto brute = benchmark(testingData, bruteClassify, 1);
    auto kd = benchmark(testingData, kdClassify, 1);
    double bruteAccuracy = 100.0 * brute.correct / testingData.size();
    double kdAccuracy = 100.0 * kd.correct / testingData.size();

    // Generate the confusion matrix and check that both classifiers agree.
    int truePositive = 0, trueNegative = 0, falsePositive = 0, falseNegative = 0;
    size_t disagreements = 0;
    for (const auto& point : testingData) {
        int prediction = bruteClassify(point.features);
        int kdPrediction = kdClassify(point.features);

        if (prediction != kdPrediction) disagreements++;
        if (point.label == 1 && prediction == 1) truePositive++;
        else if (point.label == 0 && prediction == 0) trueNegative++;
        else if (point.label == 0 && prediction == 1) falsePositive++;
        else if (point.label == 1 && prediction == 0) falseNegative++;
    }

    // Repeat both searches to get more consistent runtime measurements.
    auto bruteBenchmark = benchmark(testingData, bruteClassify, trials);
    auto kdBenchmark = benchmark(testingData, kdClassify, trials);

    // Print classification results, confusion matrix and runtime comparison.
    std::cout << "\n===== Classification Results =====\n"
              << "Training points: " << trainingData.size() << "\n"
              << "Testing points: " << testingData.size() << "\n"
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

    std::cout << "\n===== Confusion Matrix =====\n"
              << "True Positives: " << truePositive << "\n"
              << "True Negatives: " << trueNegative << "\n"
              << "False Positives: " << falsePositive << "\n"
              << "False Negatives: " << falseNegative << "\n";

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

    return 0;
}
