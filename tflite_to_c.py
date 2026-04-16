with open("shot_model.tflite", "rb") as f:
    model = f.read()

with open("model.h", "w") as f:
    f.write("unsigned char shot_model_tflite[] = {\n")

    for i, byte in enumerate(model):
        if i % 12 == 0:
            f.write("\n ")

        f.write("0x{:02x}, ".format(byte))

    f.write("\n};\n")
    f.write("unsigned int shot_model_tflite_len = {};\n".format(len(model)))

print("model.h generated successfully")