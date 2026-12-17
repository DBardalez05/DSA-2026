#include "Dataset.h"
#include "Experiments.h"

int main() {
    const size_t windowSize = 4096;
    const double sampleRate = 48000;
    const size_t k = 3;
    const int trials = 1000;
    const int experimentTrials = 100;

    // Store each recording with its label and motor load
    const std::vector<Recording> recordings = {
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

    // Load the 0 and 2 HP training data and the 1 HP validation data
    auto data = loadDataset(recordings, windowSize, sampleRate, 2, true);

    // Build the KD tree and compare both classifiers
    double buildTime;
    auto root = buildTimedTree(data.trainingData, buildTime);
    runBaseline(data, root.get(), buildTime, k, trials);

    // Change one variable at a time and compare accuracy and runtime
    runKExperiment(data, root.get(), experimentTrials);
    runSizeExperiment(data, k, experimentTrials);
    runDimensionExperiment(recordings, windowSize, sampleRate, k, experimentTrials);

    // Investigate the effect of noise on classification performance
    runNoiseExperiment(recordings, windowSize, sampleRate, k, experimentTrials);

    // Evaluate our final classifier using the unseen 3 HP recordings
    std::cout << "\n===== Final 3 HP Evaluation =====\n";

    auto finalData = loadDataset(recordings, windowSize, sampleRate, 0, true, 3);

    double finalBuildTime;
    auto finalRoot = buildTimedTree(finalData.trainingData, finalBuildTime);

    runBaseline(finalData, finalRoot.get(), finalBuildTime, k, trials);
    
    return 0;
}
