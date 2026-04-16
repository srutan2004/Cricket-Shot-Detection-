import numpy as np
import pandas as pd

file_path = "shots.txt"

shots = []
current = []

with open(file_path) as f:
    for line in f:
        line = line.strip()

        if line == "END_SAMPLE":
            if len(current) > 0:
                shots.append(current)
                current = []
        else:
            parts = line.split(",")

            if len(parts) == 7:
                ax,ay,az,gx,gy,gz,label = parts
                current.append([
                    float(ax),
                    float(ay),
                    float(az),
                    float(gx),
                    float(gy),
                    float(gz),
                    label
                ])

features = []

for shot in shots:

    data = np.array(shot)

    ax = data[:,0].astype(float)
    ay = data[:,1].astype(float)
    az = data[:,2].astype(float)

    gx = data[:,3].astype(float)
    gy = data[:,4].astype(float)
    gz = data[:,5].astype(float)

    label = data[0,6]

    gyro_mag = np.sqrt(gx**2 + gy**2 + gz**2)

    max_gyro = np.max(gyro_mag)
    mean_gyro = np.mean(gyro_mag)
    std_gyro = np.std(gyro_mag)

    mean_ay = np.mean(ay)
    max_ay = np.max(ay)

    mean_ax = np.mean(ax)

    features.append([
        max_gyro,
        mean_gyro,
        std_gyro,
        mean_ay,
        max_ay,
        mean_ax,
        label
    ])

df = pd.DataFrame(features,
columns=[
"max_gyro",
"mean_gyro",
"std_gyro",
"mean_ay",
"max_ay",
"mean_ax",
"label"
])

df.to_csv("features.csv", index=False)

print("Feature dataset saved as features.csv")