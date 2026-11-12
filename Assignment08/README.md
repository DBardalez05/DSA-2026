
# Assignment 8: K-D Trees and Nearest Neighbor Search

## Implementation I did

For this assignmnet I implemented a k-d tree that cna take in points with any number of dimensions, along with a brute-force nearest-neighbor search for comparison. The k-d tree uses median splitting to build the tree and backtracking with pruning to find the closest point.

## Benchmark Results

For a comparison I tested both algorithms using 1,000 random query points for each combination of dimensions and dataset sizes. All times are in milliseconds.

| Dimensions | Points | Build (ms) | KD Search (ms) | Brute Force (ms) |
|---|---:|---:|---:|---:|
| 2 | 10 | 0.010 | 0.282 | 0.343 |
| 2 | 100 | 0.159 | 0.933 | 2.956 |
| 2 | 1,000 | 1.101 | 0.707 | 28.142 |
| 2 | 10,000 | 15.640 | 1.216 | 318.958 |
| 3 | 10 | 0.018 | 0.807 | 0.907 |
| 3 | 100 | 0.128 | 1.621 | 4.828 |
| 3 | 1,000 | 1.324 | 1.457 | 57.877 |
| 3 | 10,000 | 23.764 | 3.137 | 561.792 |
| 5 | 10 | 0.010 | 1.500 | 0.681 |
| 5 | 100 | 0.098 | 4.075 | 8.145 |
| 5 | 1,000 | 2.273 | 11.836 | 77.656 |
| 5 | 10,000 | 16.574 | 12.978 | 893.604 |

## Analysis

The k-d tree generally performed better as the number of points increased. For example form teh data I got, with 10,000 points in 2D, searching the k-d tree was about 262 times faster than brute force. This is because the k-d tree can prune entire subtrees instead of checking every point.

I also noticed that increasing the number of dimensions generally made k-d tree searches slower. With smaller datasets, brute force can sometimes be faster because it has less overhead. Building the k-d tree also has an upfront cost, so sometimes it can be more beneficial when many nearest-neighbor searches are performed using the same dataset.

## Running the Code

To cmpile and run the benchmarks:

```powershell
g++ -std=c++17 -O2 main.cpp benchmark.cpp -o benchmark.exe
.\benchmark.exe
```

Compile and run the tests:

```powershell
g++ -std=c++17 -O2 tests.cpp -o tests.exe
.\tests.exe
```
