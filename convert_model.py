import tensorflow as tf

model = tf.keras.models.load_model("shot_model.h5")

converter = tf.lite.TFLiteConverter.from_keras_model(model)

converter.optimizations = [tf.lite.Optimize.DEFAULT]

tflite_model = converter.convert()

open("shot_model.tflite", "wb").write(tflite_model)

print("TinyML model created")