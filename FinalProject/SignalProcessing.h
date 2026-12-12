#pragma once

#include <vector>
#include <complex>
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
inline double calculatePeakFrequency(const std::vector<std::complex<double>>& spectrum, double sampleRate) {
    if (spectrum.size() < 2) {
        throw std::invalid_argument("Invalid FFT window");
    }

    double peakMagnitude = 0.0;
    size_t peakBin = 0;

    // Only look at half the FFT and ignore the DC component
    for (size_t i = 1; i <= spectrum.size() / 2; i++) {
        double magnitude = std::abs(spectrum[i]);

        if (magnitude > peakMagnitude) {
            peakMagnitude = magnitude;
            peakBin = i;
        }
    }

    // Convert the bin index into an actual frequency
    return peakBin * sampleRate / spectrum.size();
}

// Calculate the energy within a given frequency range
inline double calculateBandEnergy(const std::vector<std::complex<double>>& spectrum, double sampleRate, double lowFrequency, double highFrequency) {
    if (spectrum.size() < 2) {
        throw std::invalid_argument("Invalid FFT window");
    }

    double energy = 0.0;

    for (size_t i = 1; i <= spectrum.size() / 2; i++) {
        double frequency = i * sampleRate / spectrum.size();

        // Only add the squared magnitude if it is within our range
        if (frequency >= lowFrequency && frequency < highFrequency) {
            energy += std::norm(spectrum[i]);
        }
    }
    return energy;
}

// Represent each window using RMS, peak frequency and frequency bands
inline std::vector<double> extractFeatures(const std::vector<double>& window, double sampleRate, size_t bandCount = 2) {
    double rms = calculateRMS(window);

    // Calculate the FFT once and reuse it
    auto spectrum = fft(window);
    double peakFrequency = calculatePeakFrequency(spectrum, sampleRate);
    std::vector<double> features = {rms, peakFrequency};

    // If there are no frequency bands, only return RMS and peak frequency
    if (bandCount == 0) {
        return features;
    }

    // Divide the usable frequency range into equal bands
    double bandWidth = (sampleRate / 2) / bandCount;

    for (size_t i = 0; i < bandCount; i++) {
        double lowFrequency = i * bandWidth;
        double highFrequency = (i + 1) * bandWidth;

        features.push_back(calculateBandEnergy(spectrum, sampleRate, lowFrequency, highFrequency));
    }

    return features;
}

// Extract the features for every complete window
inline std::vector<std::vector<double>> extractWindowFeatures(const std::vector<double>& samples, size_t windowSize, double sampleRate, size_t bandCount = 2) {
    if (windowSize == 0) {
        throw std::invalid_argument("Window size cannot be zero");
    }

    std::vector<std::vector<double>> features;

    for (size_t start = 0; start + windowSize <= samples.size(); start += windowSize) {
        std::vector<double> window(samples.begin() + start, samples.begin() + start + windowSize);

        features.push_back(extractFeatures(window, sampleRate, bandCount));
    }

    return features;
}