#pragma once

#include <vector>
#include <cmath>
#include <stdexcept>
#include "../Assignment06/Fourier.h"

// Calculate the overall magnitude of the vibration
inline double calculateRMS(const std::vector<double>& samples) {
    if (samples.empty()) {
        throw std::invalid_argument("Cannot calculate RMS of empty data");
    }

    double sum = 0.0;
    for (double x : samples) {
        sum += x * x;
    }

    return std::sqrt(sum / samples.size());
}

// Split the samples into windows and calculate the RMS of each one
inline std::vector<double> calculateWindowRMS(const std::vector<double>& samples, size_t windowSize) {
    if (windowSize == 0) {
        throw std::invalid_argument("Window size cannot be zero");
    }

    std::vector<double> rmsValues;

    // Ignore leftover samples that don't make up a complete window
    for (size_t start = 0; start + windowSize <= samples.size(); start += windowSize) {
        std::vector<double> window(samples.begin() + start, samples.begin() + start + windowSize);
        rmsValues.push_back(calculateRMS(window));
    }

    return rmsValues;
}

// Find the frequency with the largest magnitude
inline double calculatePeakFrequency(const std::vector<double>& window, double sampleRate) {
    auto spectrum = fft(window);

    if (spectrum.size() < 2) {
        throw std::invalid_argument("Invalid FFT window");
    }

    double peakMagnitude = 0.0;
    size_t peakBin = 0;

    // Only look at half the FFT since the other half is mirrored
    // Start at 1 to ignore the DC component
    for (size_t i = 1; i <= spectrum.size() / 2; i++) {
        double magnitude = std::abs(spectrum[i]);

        if (magnitude > peakMagnitude) {
            peakMagnitude = magnitude;
            peakBin = i;
        }
    }

    // Convert the bin index into an actual frequency
    return peakBin * sampleRate / window.size();
}

// Calculate the energy within a given frequency range
inline double calculateBandEnergy(const std::vector<double>& window, double sampleRate,
                                  double lowFrequency, double highFrequency) {
    auto spectrum = fft(window);

    if (spectrum.size() < 2) {
        throw std::invalid_argument("Invalid FFT window");
    }

    double energy = 0.0;

    for (size_t i = 1; i <= spectrum.size() / 2; i++) {
        double frequency = i * sampleRate / window.size();

        // Only add the squared magnitude if the frequency is within our range
        if (frequency >= lowFrequency && frequency < highFrequency) {
            energy += std::norm(spectrum[i]);
        }
    }

    return energy;
}

// Represent each window using four features instead of all 4096 samples
inline std::vector<double> extractFeatures(const std::vector<double>& window, double sampleRate) {
    double rms = calculateRMS(window);
    double peakFrequency = calculatePeakFrequency(window, sampleRate);

    // Split the usable frequency range into two bands
    double lowEnergy = calculateBandEnergy(window, sampleRate, 0, sampleRate / 4);
    double highEnergy = calculateBandEnergy(window, sampleRate, sampleRate / 4, sampleRate / 2);

    return {rms, peakFrequency, lowEnergy, highEnergy};
}

// Extract and store the four features for every complete window
inline std::vector<std::vector<double>> extractWindowFeatures(
    const std::vector<double>& samples, size_t windowSize, double sampleRate) {

    if (windowSize == 0) {
        throw std::invalid_argument("Window size cannot be zero");
    }

    std::vector<std::vector<double>> features;

    for (size_t start = 0; start + windowSize <= samples.size(); start += windowSize) {
        std::vector<double> window(samples.begin() + start, samples.begin() + start + windowSize);
        features.push_back(extractFeatures(window, sampleRate));
    }

    return features;
}