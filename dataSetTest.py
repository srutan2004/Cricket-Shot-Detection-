import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

file_path = "data.txt"   # your pasted file

rows = []

with open(file_path, "r") as f:
    for line in f:
        line = line.strip()

        # (keep only actual data rows)
        if line.count(",") == 6 and not line.startswith("ax"):
            try:
                ax,ay,az,gx,gy,gz,label = line.split(",")
                rows.append([
                    float(ax),
                    float(ay),
                    float(az),
                    float(gx),
                    float(gy),
                    float(gz),
                    label
                ])
            except:
                pass

df = pd.DataFrame(rows, columns=["ax","ay","az","gx","gy","gz","label"])

# (Compute gyro magnitude)
df["gyro_mag"] = np.sqrt(df.gx**2 + df.gy**2 + df.gz**2)

# (Separate classes)
drive = df[df.label == "drive"]
pull = df[df.label == "pull"]

# (Plot Gyroscope Magnitude)
plt.figure()
plt.plot(drive["gyro_mag"].values, label="Drive")
plt.plot(pull["gyro_mag"].values, label="Pull")
plt.title("Gyroscope Magnitude")
plt.xlabel("Time Step")
plt.ylabel("Gyro Magnitude")
plt.legend()
plt.show()

# (Plot Accelerometer)
plt.figure()
plt.plot(drive["ax"].values, label="Drive ax")
plt.plot(pull["ax"].values, label="Pull ax")
plt.title("Accelerometer X")
plt.legend()
plt.show()

plt.figure()
plt.plot(drive["ay"].values, label="Drive ay")
plt.plot(pull["ay"].values, label="Pull ay")
plt.title("Accelerometer Y")
plt.legend()
plt.show()

plt.figure()
plt.plot(drive["az"].values, label="Drive az")
plt.plot(pull["az"].values, label="Pull az")
plt.title("Accelerometer Z")
plt.legend()
plt.show()

# (Extract peak gyroscope values for each shot)
shot_size = 40

drive_peaks = []
pull_peaks = []

for i in range(0, len(drive), shot_size):
    shot = drive.iloc[i:i+shot_size]
    drive_peaks.append(shot["gyro_mag"].max())

for i in range(0, len(pull), shot_size):
    shot = pull.iloc[i:i+shot_size]
    pull_peaks.append(shot["gyro_mag"].max())

# (Plot peak rotation per shot)
plt.figure()
plt.scatter(range(len(drive_peaks)), drive_peaks, label="Drive")
plt.scatter(range(len(pull_peaks)), pull_peaks, label="Pull")
plt.ylabel("Peak Gyro Magnitude")
plt.title("Peak Rotation Per Shot")
plt.legend()
plt.show()