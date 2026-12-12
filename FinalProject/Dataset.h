#pragma once

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "SignalProcessing.h"
#include "Normalization.h"
#include "Classifier.h"

// Store each recording with its label and motor load
struct Recording {
    std::string filename;
    int label;
    int load;
};

struct Dataset {
    std::vector<LabeledPoint> trainingData, testingData;
    FeatureRanges ranges;
};

// Read the accelerometer samples from a CSV file
inline std::vector<double> loadCSV(const std::string& filename) {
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

// Load and normalize the training and validation points
inline Dataset loadDataset(const std::vector<Recording>& recordings, size_t windowSize, double sampleRate, size_t bandCount = 2, bool printWindows = false, int evaluationLoad = 1) {
    Dataset data;
    std::vector<std::vector<double>> trainingFeatures;

    for (const auto& recording : recordings) {
        // Only load the training recordings and the selected evaluation load
        if (recording.load != 0 && recording.load != 2 &&
            recording.load != evaluationLoad) {
            continue;
        }

        auto samples = loadCSV("data/processed/" + recording.filename + ".csv");
        auto features = extractWindowFeatures(samples, windowSize, sampleRate, bandCount);
        if (printWindows) {
            std::cout << recording.filename << ": " << features.size() << " windows\n";
        }

        // Train on 0 and 2 HP and validate using 1 HP
        for (const auto& point : features) {
            if (recording.load == 0 || recording.load == 2) {
                data.trainingData.push_back({point, recording.label});
                trainingFeatures.push_back(point);
            }
            else {
                data.testingData.push_back({point, recording.label});
            }
        }
    }

    // Use the training ranges for both sets so we don't use validation data to fit them
    data.ranges = calculateFeatureRanges(trainingFeatures);
    for (auto& point : data.trainingData) {
        point.features = normalizeFeatures(point.features, data.ranges);
    }
    for (auto& point : data.testingData) {
        point.features = normalizeFeatures(point.features, data.ranges);
    }
    if (data.testingData.empty()) {
        throw std::runtime_error("Testing data is empty");
    }
    return data;
}
