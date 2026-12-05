
from scipy.io import loadmat
import numpy as np

files = {
    "97": "normal",
    "98": "normal_1hp",
    "109": "faulty",
    "110": "faulty_1hp"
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
