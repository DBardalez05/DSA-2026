# DSA Project: Machine Vibration Fault Detection

## Project Overview

For my DSA final project, I am creating a C++ program that analyzes vibration data from motors to determine whether they are healthy or showing signs of a fault. I'm using real accelerometer recordings from the Case Western Reserve University (CWRU) Bearing Data Center.

My goal is to use FFT to extract frequency information from the signals and then implement k-nearest-neighbor (k-NN) classification. I also plan to compare brute-force searching against k-d trees to see how their performance changes with different dataset sizes and feature dimensions.

## First Check-in — November 19

### What I've Done

I downloaded two recordings from the CWRU dataset:

- `97.mat` — Healthy bearing (0 HP)
- `109.mat` — Inner-race bearing fault (0 HP)

I used Python with SciPy and NumPy to convert the MATLAB files into CSV files. Then I wrote C++ code to read the accelerometer measurements.

Each recording contains 243,938 samples.

I implemented two functions in `SignalProcessing.h`:

- `calculateRMS()` calculates the Root Mean Square (RMS) of a signal, which represents its overall magnitude.
- `calculateWindowRMS()` divides the signal into smaller windows and calculates the RMS of each one.

I used windows of 4,096 samples, which gave me 59 complete windows per recording. I ignored the remaining samples that didn't make up a complete window.

### Initial Results

| Condition | Overall RMS |
|---|---:|
| Healthy bearing | 0.073764 |
| Faulty bearing | 0.588 |

The faulty recording had approximately 8 times the RMS vibration magnitude of the healthy recording.

I also calculated and plotted the RMS values for all 59 windows.

![Healthy vs Faulty Bearing RMS](window_rms.png)

From the graph, I noticed that both recordings had relatively consistent RMS values across their windows. However, the faulty recording consistently had much higher RMS values than the healthy recording.

This was a good first observation, but it didn't mean the program could reliably detect faults yet. I needed to test more recordings and motor conditions.

## Second Check-in — December 7

### What I've Done

Since the first check-in, I've downloaded two additional recordings:

- `98.mat` — Healthy bearing (1 HP)
- `110.mat` — Inner-race bearing fault (1 HP)

I wanted to see how well my program could detect faults when testing data from a different motor load than what it was trained on.

| Condition | Motor Load | Samples | Windows | RMS |
|---|---:|---:|---:|---:|
| Healthy | 0 HP | 243,938 | 59 | 0.073764 |
| Faulty | 0 HP | 243,938 | 59 | 0.588 |
| Healthy | 1 HP | 483,903 | 118 | 0.066352 |
| Faulty | 1 HP | 486,224 | 118 | 0.278691 |

I reused my FFT implementation from Assignment 6 to extract frequency information from each window.

Instead of working with all 4,096 samples, I can now represent each window using four features:

- RMS
- Peak frequency
- Low-frequency energy
- High-frequency energy

One issue I ran into when comparing these features was that they had very different numerical scales. For example, frequency could be in the thousands while RMS could be less than 1. This would cause frequency to have a much larger impact on the distance calculation just because of its magnitude.

To solve this, I implemented min-max normalization in `Normalization.h`. This allows me to compare changes in each feature relative to its range in the training data.

I also implemented two classifiers:

- `Classifier.h` — Brute-force nearest-neighbor classification.
- `LabeledKDTree.h` — KD-tree nearest-neighbor classification based on my implementation from Assignment 8.

Both classifiers currently use one nearest neighbor (K = 1). They calculate the squared Euclidean distance between feature vectors and use the label of the closest training point to make a prediction.

I assigned each window a label of 0 for healthy and 1 for faulty.

### Training and Testing Data

I used the 0 HP recordings for training and the 1 HP recordings for testing.

| Dataset | Healthy Windows | Faulty Windows | Total |
|---|---:|---:|---:|
| Training (0 HP) | 59 | 59 | 118 |
| Testing (1 HP) | 118 | 118 | 236 |

I calculated the normalization ranges using only the training data and then used those same ranges for the testing data. This ensures that both datasets are being compared on the same scale without using information from the testing data during training.

### Preliminary Results

| Metric | Brute Force | KD Tree |
|---|---:|---:|
| Correct predictions | 156/236 | 156/236 |
| Accuracy | 66.10% | 66.10% |
| Average search runtime | 0.056950 ms | 0.078892 ms |

Both classifiers made the same predictions for all 236 testing windows. This was good to see because I wanted to verify that my KD-tree implementation was producing the same classifications as brute force.

Although the accuracy was lower than I wanted, I implemented a confusion matrix to better understand where the incorrect predictions were coming from.

| Actual / Predicted | Healthy | Faulty |
|---|---:|---:|
| Healthy | 38 | 80 |
| Faulty | 0 | 118 |

What I found interesting was that the program correctly identified every faulty window but incorrectly classified 80 healthy windows as faulty.

- Fault detection rate: 100%
- False positive rate: 67.80%
- False negatives: 0

I want to investigate whether certain features are having too much of an impact on the predictions. I also want to see if adding more training recordings from different motor loads will help improve the accuracy.

### Runtime Comparison

Since the runtimes were relatively small and changed between runs, I repeated the classification process 1,000 times and calculated the average runtime.

- Training points: 118
- Testing points: 236
- Benchmark trials: 1,000
- Total predictions per classifier: 236,000
- KD-tree construction time: 0.0864 ms
- Average KD-tree search speedup: 0.722x

The average runtime represents how long it takes each classifier to classify all 236 testing windows. I measured the KD-tree construction time separately since the tree only needs to be built once.

I was expecting the KD tree to be faster, but brute force actually performed better with the current dataset. I think this may be because I'm working with a relatively small number of training points and the overhead of searching the tree outweighs its benefits.

I want to see if this changes once I add more recordings and increase the size of the training dataset.

Since I've only used four recordings so far, I'm treating these results as a baseline rather than a conclusion about how well the program can detect faults.

## How to Run the Code

The project uses C++17 and Python 3 with NumPy, SciPy, and Matplotlib.

First, install the Python libraries:

```powershell
python -m pip install numpy scipy matplotlib
```

Download the following files from the CWRU dataset and place them in `data/raw/`:

- `97.mat`
- `98.mat`
- `109.mat`
- `110.mat`

From the `FinalProject` folder, convert the MATLAB recordings into CSV files:

```powershell
python convert_data.py
```

Then compile and run the C++ program:

```powershell
g++ -std=c++17 -O2 main.cpp -o main.exe
.\main.exe
```

The program outputs the RMS values, classification accuracy, confusion matrix, prediction agreement, and runtime comparison.

To generate the RMS graph:

```powershell
python plot_rms.py
```

This creates `window_rms.png` using the results saved in `data/processed/window_rms.csv`.

## Next Steps

For the remainder of the project, I plan to:

- Expand the dataset to include more motor loads, fault types, and fault sizes.
- Experiment with different combinations of features to see which ones are better for detecting faults.
- Experiment with different frequency bands and feature dimensions.
- Investigate whether giving certain features more weight improves classification accuracy.
- Compare brute-force and KD-tree performance as the training dataset increases in size.
- Extend the classifiers to support multiple nearest neighbors (K = 3 and K = 5).
- Generate graphs comparing classification accuracy and runtime.

If time allows, I also want to introduce noise into the vibration signals to see how it affects classification accuracy.

## Dataset

Case Western Reserve University Bearing Data Center:

https://engineering.case.edu/bearingdatacenter/download-data-file