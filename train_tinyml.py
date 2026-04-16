import pandas as pd
import tensorflow as tf

from sklearn.model_selection import train_test_split, cross_val_score
from sklearn.preprocessing import LabelEncoder, StandardScaler
from scikeras.wrappers import KerasClassifier


# (Load dataset)
df = pd.read_csv("features.csv")

X = df.drop("label", axis=1).values
y = df["label"]


# (Normalize features)
scaler = StandardScaler()
X = scaler.fit_transform(X)

print("Scaler mean:", scaler.mean_)
print("Scaler scale:", scaler.scale_)


# (Encode labels)
encoder = LabelEncoder()
y = encoder.fit_transform(y)


# (Train/Test split)
X_train, X_test, y_train, y_test = train_test_split(
    X, y, test_size=0.2, random_state=42
)


# (Model builder)
def create_model():

    model = tf.keras.Sequential([
        tf.keras.layers.Input(shape=(6,)),
        tf.keras.layers.Dense(16, activation='relu'),
        tf.keras.layers.Dense(8, activation='relu'),
        tf.keras.layers.Dense(len(set(y)), activation='softmax')
    ])

    model.compile(
        optimizer='adam',
        loss='sparse_categorical_crossentropy',
        metrics=['accuracy']
    )

    return model


# (Train model)
model = create_model()

model.fit(
    X_train,
    y_train,
    epochs=60,
    verbose=1
)


# (Evaluate model)
loss, acc = model.evaluate(X_test, y_test)

print("Test Accuracy:", acc)


# (Save model)
model.save("shot_model.h5")


# (Cross Validation)
clf = KerasClassifier(
    model=create_model,
    epochs=60,
    verbose=0
)

scores = cross_val_score(clf, X, y, cv=5)

print("Cross Validation Accuracy:", scores)
print("Mean Accuracy:", scores.mean())