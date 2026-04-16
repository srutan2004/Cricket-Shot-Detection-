#include <Wire.h>
#include <MPU6050.h>
#include <math.h>

#include "model.h"
#include <tflm_esp32.h>
#include <eloquent_tinyml.h>

// (BLE Libraries)
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define ARENA_SIZE 10000
#define SAMPLE_COUNT 40
#define SWING_THRESHOLD 2.2
#define TF_NUM_OPS 5

#define RED_LED 25
#define GREEN_LED 26

Eloquent::TF::Sequential<TF_NUM_OPS, ARENA_SIZE> tf;
MPU6050 mpu;

int16_t ax, ay, az, gx, gy, gz;

float ax_arr[SAMPLE_COUNT];
float ay_arr[SAMPLE_COUNT];
float az_arr[SAMPLE_COUNT];
float gx_arr[SAMPLE_COUNT];
float gy_arr[SAMPLE_COUNT];
float gz_arr[SAMPLE_COUNT];

float mean_vals[6] = {
    2347.92332, 870.000598, 704.855741,
    -0.761694444, -0.0511555556, 0.880736667};

float scale_vals[6] = {
    1345.36002, 624.508613, 433.216470,
    0.413419011, 0.643625493, 0.272325849};

// (BLE Globals)
BLEServer *pServer = NULL;
BLECharacteristic *pCharacteristic = NULL;
bool deviceConnected = false;

// (Generate UUIDs at https://www.uuidgenerator.net/)
#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

// (Callback to handle phone connecting and disconnecting)
class MyServerCallbacks : public BLEServerCallbacks
{
  void onConnect(BLEServer *pServer)
  {
    deviceConnected = true;
    Serial.println("Phone connected via BLE!");
  };

  void onDisconnect(BLEServer *pServer)
  {
    deviceConnected = false;
    Serial.println("Phone disconnected. Restarting advertising...");
    pServer->startAdvertising(); // (Keep broadcasting so you can reconnect)
  }
};

void setup()
{
  Serial.begin(115200);
  delay(2000);

  Wire.begin(21, 22);

  mpu.initialize();
  mpu.setSleepEnabled(false);
  mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_2000);

  Serial.println("MPU6050 ready");

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  tf.setNumInputs(6);
  tf.setNumOutputs(2);

  tf.resolver.AddFullyConnected();
  tf.resolver.AddSoftmax();

  while (!tf.begin(shot_model_tflite).isOk())
  {
    Serial.println(tf.exception.toString());
    delay(1000);
  }
  Serial.println("TinyML model loaded");

  // (BLE Setup)
  BLEDevice::init("ESP32_Shot_Tracker"); // (This is the name your phone will see)
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  // (Create characteristic that can be read and notify phone of changes)
  pCharacteristic = pService->createCharacteristic(
      CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_READ |
          BLECharacteristic::PROPERTY_NOTIFY);

  // (Add BLE2902 descriptor - required for notifications)
  pCharacteristic->addDescriptor(new BLE2902());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);
  pAdvertising->setMinPreferred(0x0); // (Helps with iPhone connections)
  BLEDevice::startAdvertising();

  Serial.println("BLE is ready. Waiting for a phone connection...");
}

void loop()
{
  mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

  float ax_n = ax / 16384.0;
  float ay_n = ay / 16384.0;
  float az_n = az / 16384.0;

  float accel_mag = sqrtf(ax_n * ax_n + ay_n * ay_n + az_n * az_n);

  if (accel_mag < SWING_THRESHOLD)
    return;

  Serial.println("Swing detected");

  for (int i = 0; i < SAMPLE_COUNT; i++)
  {
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    ax_arr[i] = ax / 16384.0;
    ay_arr[i] = ay / 16384.0;
    az_arr[i] = az / 16384.0;

    gx_arr[i] = gx / 131.0;
    gy_arr[i] = gy / 131.0;
    gz_arr[i] = gz / 131.0;

    delay(10);
  }

  float max_gyro = 0;
  float mean_gyro = 0;
  float std_gyro = 0;
  float mean_ay = 0;
  float max_ay = -100;
  float mean_ax = 0;

  float gyro_mag[SAMPLE_COUNT];

  for (int i = 0; i < SAMPLE_COUNT; i++)
  {
    gyro_mag[i] = sqrtf(
        gx_arr[i] * gx_arr[i] +
        gy_arr[i] * gy_arr[i] +
        gz_arr[i] * gz_arr[i]);

    if (gyro_mag[i] > max_gyro)
      max_gyro = gyro_mag[i];

    mean_gyro += gyro_mag[i];
    mean_ay += ay_arr[i];
    mean_ax += ax_arr[i];

    if (ay_arr[i] > max_ay)
      max_ay = ay_arr[i];
  }

  mean_gyro /= SAMPLE_COUNT;
  mean_ay /= SAMPLE_COUNT;
  mean_ax /= SAMPLE_COUNT;

  for (int i = 0; i < SAMPLE_COUNT; i++)
    std_gyro += powf(gyro_mag[i] - mean_gyro, 2);

  std_gyro = sqrtf(std_gyro / SAMPLE_COUNT);

  float features[6];
  features[0] = max_gyro;
  features[1] = mean_gyro;
  features[2] = std_gyro;
  features[3] = mean_ay;
  features[4] = max_ay;
  features[5] = mean_ax;

  for (int i = 0; i < 6; i++)
    features[i] = (features[i] - mean_vals[i]) / scale_vals[i];

  if (!tf.predict(features).isOk())
  {
    Serial.println(tf.exception.toString());
    return;
  }

  int shot = tf.classification;

  if (shot == 0)
  {
    Serial.println("Shot: DRIVE");
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);

    // (Send BLE notification if phone is connected)
    if (deviceConnected)
    {
      pCharacteristic->setValue("DRIVE");
      pCharacteristic->notify();
    }
  }
  else
  {
    Serial.println("Shot: PULL");
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);

    // (Send BLE notification if phone is connected)
    if (deviceConnected)
    {
      pCharacteristic->setValue("PULL");
      pCharacteristic->notify();
    }
  }

  Serial.println("----------------");
  delay(2000); // (Cool-down before detecting next swing)
}
