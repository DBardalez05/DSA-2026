from scipy.io import loadmat
import numpy as np

# Recordings for each bearing condition at different motor loads
files = {
    "97": "normal",
    "98": "normal_1hp",
    "99": "normal_2hp",
    "100": "normal_3hp",

    "109": "faulty",
    "110": "faulty_1hp",
    "111": "faulty_2hp",
    "112": "faulty_3hp",

    "135": "outer_0hp",
    "136": "outer_1hp",
    "137": "outer_2hp",
    "138": "outer_3hp",

    "122": "ball_0hp",
    "123": "ball_1hp",
    "124": "ball_2hp",
    "125": "ball_3hp"
}

for file_id, label in files.items():
    # Load the MATLAB recording
    data = loadmat(f"data/raw/{file_id}.mat")

    # Extract drive-end accelerometer measurements
    key = f"X{file_id.zfill(3)}_DE_time"
    signal = data[key].flatten()

    # Save measurements as CSV
    np.savetxt(f"data/processed/{label}.csv", signal)

    print(f"{label}: {len(signal)} samples converted")