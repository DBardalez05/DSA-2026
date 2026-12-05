
import csv
import matplotlib.pyplot as plt

windows = []
normal = []
faulty = []

with open("data/processed/window_rms.csv", "r") as file:
    reader = csv.DictReader(file)

    for row in reader:
        windows.append(int(row["Window"]))
        normal.append(float(row["Normal_RMS"]))
        faulty.append(float(row["Faulty_RMS"]))

plt.plot(windows, normal, label="Healthy")
plt.plot(windows, faulty, label="Faulty")

plt.xlabel("Window Number")
plt.ylabel("RMS")
plt.title("Healthy vs Faulty Bearing Vibration")
plt.legend()
plt.grid(True)

plt.savefig("window_rms.png", dpi=300)
plt.show()
