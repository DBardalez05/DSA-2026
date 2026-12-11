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

// Store the information needed for each recording
struct Recording {
    std::string filename;
    int label;
    int load;
};

int main() {
    const size_t windowSize = 4096;
    const double sampleRate = 48000;
    const int trials = 1000;
    const size_t k = 3;

    // Store each recording with its label and motor load
    std::vector<Recording> recordings = {
        {"normal", 0, 0},
        {"normal_1hp", 0, 1},
        {"normal_2hp", 0, 2},
        {"normal_3hp", 0, 3},

        {"faulty", 1, 0},
        {"faulty_1hp", 1, 1},
        {"faulty_2hp", 1, 2},
        {"faulty_3hp", 1, 3},

        {"outer_0hp", 2, 0},
        {"outer_1hp", 2, 1},
        {"outer_2hp", 2, 2},
        {"outer_3hp", 2, 3},

        {"ball_0hp", 3, 0},
        {"ball_1hp", 3, 1},
        {"ball_2hp", 3, 2},
        {"ball_3hp", 3, 3}
    };

    std::vector<LabeledPoint> trainingData, testingData;
    std::vector<std::vector<double>> trainingFeatures;

    // Go through each recording and extract its features
    for (const auto& recording : recordings) {

        // Save the 3 HP recordings for our final evaluation
        if (recording.load == 3) {
            continue;
        }

        auto samples = loadCSV("data/processed/" + recording.filename + ".csv");
        auto features = extractWindowFeatures(samples, windowSize, sampleRate);

        std::cout << recording.filename << ": "
                  << features.size() << " windows\n";

        // Train on 0 and 2 HP and validate using 1 HP
        for (const auto& point : features) {
            if (recording.load == 0 || recording.load == 2) {
                trainingData.push_back({point, recording.label});
                trainingFeatures.push_back(point);
            }
            else {
                testingData.push_back({point, recording.label});
            }
        }
    }

    // Calculate the ranges using only the training data
    FeatureRanges ranges = calculateFeatureRanges(trainingFeatures);

    // Normalize both datasets using the same ranges
    for (auto& point : trainingData) {
        point.features = normalizeFeatures(point.features, ranges);
    }

    for (auto& point : testingData) {
        point.features = normalizeFeatures(point.features, ranges);
    }

    if (testingData.empty()) {
        throw std::runtime_error("Testing data is empty");
    }

    // Build the KD tree and measure its construction time separately.
    auto buildStart = Clock::now();
    auto root = buildKDTree(trainingData);
    double buildTime = std::chrono::duration<double, std::milli>(Clock::now() - buildStart).count();

    // Set up both classifiers using the same K value
    auto bruteClassify = [&trainingData, k](const std::vector<double>& features) {
        return bruteForceKNN(trainingData, features, k);
    };

    auto kdClassify = [&root, k](const std::vector<double>& features) {
        return kdTreeKNN(root.get(), features, k);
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

        // Row represents the actual label and column the predicted label
        confusion[point.label][prediction]++;

        if (prediction != kdPrediction) {
            disagreements++;
        }
    }

    // Repeat both searches to get more consistent runtime measurements.
    auto bruteBenchmark = benchmark(testingData, bruteClassify, trials);
    auto kdBenchmark = benchmark(testingData, kdClassify, trials);

    // Print classification results, confusion matrix and runtime comparison.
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

    return 0;
}
