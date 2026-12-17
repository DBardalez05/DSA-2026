# DSA Final Project: Machine Vibration Fault Detection

## Project Overview

For my DSA final project, I created a C++ program that analyzes motor bearing vibration data to determine whether a bearing is healthy or has a specific fault. I wanted to apply algorithms we learned in class to a real engineering problem related to my interests in embedded systems.

I reused and extended my FFT and KD-tree implementations from Assignments 6 and 8 and compared brute-force KNN classification against KD-tree-based KNN classification.

## Project Progress

- **First Check-in:** Loaded vibration recordings and implemented RMS and windowing.
- **Second Check-in:** Implemented FFT, normalization, and nearest-neighbor classification, achieving an initial accuracy of 66.10%.
- **Final Project:** Expanded the dataset to four bearing conditions, implemented heap-based KNN, and achieved 99.58% accuracy on previously unused 3 HP recordings.

## Dataset

I used 16 accelerometer recordings from the Case Western Reserve University (CWRU) Bearing Data Center, covering four bearing conditions:

- Healthy bearing
- Inner-race fault
- Outer-race fault
- Ball fault

Each recording was divided into non-overlapping windows of 4,096 samples.

| Dataset | Motor Load | Windows |
|---|---|---:|
| Training | 0 and 2 HP | 708 |
| Validation | 1 HP | 472 |
| Final testing | 3 HP | 474 |

## Algorithms and Data Structures

- FFT for extracting frequency information.
- RMS for measuring vibration magnitude.
- Min-max normalization for scaling features.
- Brute-force K-nearest-neighbor classification.
- KD-tree K-nearest-neighbor classification.
- Max heaps for keeping track of the K closest neighbors.

## Experiments

I performed four experiments to see how different variables affected classification accuracy and search efficiency.

- **Dataset size:** Tested training datasets ranging from 16 to 708 points.
- **K value:** Tested 1, 3, 5, 7, and 11 nearest neighbors.
- **Dimensionality:** Tested feature vectors containing 2, 4, 6, 10, and 18 dimensions.
- **Noise:** Added Gaussian noise to the validation recordings at different signal-to-noise ratios.

I found that increasing the number of neighbors and feature dimensions reduced the KD-tree's ability to prune branches without improving validation accuracy in my experiments.

With 708 training points, K = 3, and four features, the KD-tree skipped approximately 92% of the training points per query.

![Dataset size experiment](results/nodes_dataset_size.png)

## Final Results

For my final evaluation, I used RMS and dominant frequency as my two features, with K = 3.

| Metric | Brute Force | KD-tree |
|---|---:|---:|
| Classification accuracy | 99.58% | 99.58% |
| Correct predictions | 472/474 | 472/474 |
| Search runtime | 1.226 ms | 0.213 ms |

Both classifiers produced identical predictions, while the KD-tree achieved approximately a 5.76x search speedup, excluding tree construction.

The only two incorrect predictions were ball faults that were classified as healthy bearings.

![Final confusion matrix](results/heldout_confusion.png)

All experiment graphs and CSV results can be found in the `results/` folder.

## Code Organization

| File | Purpose |
|---|---|
| `main.cpp` | Runs the program and experiments |
| `SignalProcessing.h` | RMS, FFT, and feature extraction |
| `Normalization.h` | Feature normalization |
| `Classifier.h` | Brute-force KNN classification |
| `LabeledKDTree.h` | KD-tree KNN classification |
| `Dataset.h` | Loading and preparing datasets |
| `Experiments.h` | Benchmarking and experiments |
| `convert_data.py` | Converts MATLAB recordings into CSV files |
| `generate_graphs.py` | Generates graphs from recorded experiment results |
| `results/` | Experiment graphs and CSV results |

## How to Run the Program

The project uses C++17 and Python 3 with NumPy, SciPy, and Matplotlib.

### 1. Clone the repository

```powershell
git clone https://github.com/DBardalez05/DSA-2026.git
cd DSA-2026/FinalProject
```

### 2. Install the required Python libraries

```powershell
python -m pip install numpy scipy matplotlib
```

### 3. Download the dataset

Download the following MATLAB files from the CWRU Bearing Data Center:

https://engineering.case.edu/bearingdatacenter/download-data-file

| Bearing Condition | File Numbers |
|---|---|
| Healthy | 97, 98, 99, 100 |
| Inner-race fault | 109, 110, 111, 112 |
| Outer-race fault | 135, 136, 137, 138 |
| Ball fault | 122, 123, 124, 125 |

Create the data folders if they do not already exist:

```powershell
mkdir data/raw
mkdir data/processed
```

Place all 16 downloaded `.mat` files inside `data/raw/`.

### 4. Convert the data

```powershell
python convert_data.py
```

### 5. Compile and run the C++ program

```powershell
g++ -std=c++17 -O2 main.cpp -o main.exe
.\main.exe
```

The program outputs classification accuracy, runtime comparisons, confusion matrices, and experiment results.

### 6. Generate the graphs

```powershell
python generate_graphs.py
```

This generates the graphs in the `results/` folder using previously recorded benchmark results. Runtimes may vary depending on the computer used.

## Future Work

Although the program performed well, it was only tested using recordings from one experimental setup. In the future, I would like to test it on different motors and eventually implement it on an embedded system that processes vibration data directly from an accelerometer.