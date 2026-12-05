
#pragma once

#include <vector>
#include <cmath>
#include <stdexcept>
#include "../Assignment06/Fourier.h"

inline double calculateRMS(const std::vector<double>& samples) {

    if (samples.empty()) {
        throw std::invalid_argument("Cannot calculate RMS of empty data");
    }

    double sum = 0.0;

    for (double x : samples) {
        sum += x * x;
    }

    double mean = sum / samples.size();

    return std::sqrt(mean);
}


inline std::vector<double> calculateWindowRMS(const std::vector<double>& samples, size_t windowSize) {
    if (windowSize == 0) {
        throw std::invalid_argument("Window size cannot be zero");
    }
    
    std::vector<double> rmsValues;

    for (size_t start = 0; start + windowSize <= samples.size(); start += windowSize) {

        std::vector<double> window(
            samples.begin() + start,
            samples.begin() + start + windowSize
        );

        double rms = calculateRMS(window);

        // Here we store this window's RMS result
        rmsValues.push_back(rms);
    }

    return rmsValues;
}

inline double calculatePeakFrequency(
    const std::vector<double>& window, double sampleRate) {
    auto spectrum = fft(window);

    if (spectrum.size() < 2) {
        throw std::invalid_argument("Invalid FFT window");
    }
    double peakMagnitude = 0.0;
    size_t peakBin = 0;
    for (size_t i = 1; i <= spectrum.size() / 2; i++) {

        double magnitude = std::abs(spectrum[i]);

        if (magnitude > peakMagnitude) {
            peakMagnitude = magnitude;
            peakBin = i;
        }
    }

    return peakBin * sampleRate / window.size();
}

inline double calculateBandEnergy(const std::vector<double>& window, double sampleRate, double lowFrequency, double highFrequency) {
    auto spectrum = fft(window);

    if (spectrum.size() < 2) {
        throw std::invalid_argument("Invalid FFT window");
    }

    double energy = 0.0;

    for (size_t i = 1; i <= spectrum.size() / 2; i++) {

        double frequency = i * sampleRate / window.size();

        if (frequency >= lowFrequency && frequency < highFrequency) {
            energy += std::norm(spectrum[i]);
        }
    }

    return energy;
}

inline std::vector<double> extractFeatures(const std::vector<double>& window, double sampleRate) {
    double rms = calculateRMS(window);

    double peakFrequency = calculatePeakFrequency(window, sampleRate);

    double lowEnergy = calculateBandEnergy(
        window, sampleRate, 0, sampleRate / 4
    );

    double highEnergy = calculateBandEnergy(
        window, sampleRate, sampleRate / 4, sampleRate / 2
    );

    return {rms, peakFrequency, lowEnergy, highEnergy};
}

inline std::vector<std::vector<double>> extractWindowFeatures(const std::vector<double>& samples, size_t windowSize, double sampleRate) {
    if (windowSize == 0) {
        throw std::invalid_argument("Window size cannot be zero");
    }

    std::vector<std::vector<double>> features;

    for (size_t start = 0; start + windowSize <= samples.size(); start += windowSize) {

        std::vector<double> window(
            samples.begin() + start,
            samples.begin() + start + windowSize
        );

        features.push_back(extractFeatures(window, sampleRate));
    }

    return features;
}