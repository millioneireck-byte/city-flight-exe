#include <Wire.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

const int MPU_ADDR = 0x68;
BLECharacteristic *pTxCharacteristic;
bool deviceConnected = false;

float roll = 0.0f, pitch = 0.0f;
float gyroBiasX = 0.0f, gyroBiasY = 0.0f;
unsigned long lastMicros = 0;

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override { deviceConnected = true; }
  void onDisconnect(BLEServer* pServer) override {
    deviceConnected = false;
    pServer->getAdvertising()->start();
  }
};

void writeMPU(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission(true);
}

void calibrateGyro() {
  long sumX = 0, sumY = 0;
  const int samples = 200;
  for (int i = 0; i < samples; i++) {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x43);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 4, true);
    int16_t gx = (Wire.read() << 8) | Wire.read();
    int16_t gy = (Wire.read() << 8) | Wire.read();
    sumX += gx;
    sumY += gy;
    delay(5);
  }
  gyroBiasX = (sumX / (float)samples) / 131.0f;
  gyroBiasY = (sumY / (float)samples) / 131.0f;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA = GPIO 21, SCL = GPIO 22
  Wire.setClock(400000);

  writeMPU(0x6B, 0x00); // Wake MPU-6050
  writeMPU(0x1C, 0x00); // Accel +/-2g
  writeMPU(0x1B, 0x00); // Gyro +/-250 deg/s
  delay(250);
  calibrateGyro();

  BLEDevice::init("ESP32_Flight_Controller");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);
  pTxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID_TX,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());
  pService->start();
  pServer->getAdvertising()->start();

  lastMicros = micros();
}

void loop() {
  unsigned long now = micros();
  float dt = (now - lastMicros) / 1000000.0f;
  if (dt <= 0 || dt > 0.1f) dt = 0.02f;
  lastMicros = now;

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 12, true);

  int16_t ax = (Wire.read() << 8) | Wire.read();
  int16_t ay = (Wire.read() << 8) | Wire.read();
  int16_t az = (Wire.read() << 8) | Wire.read();
  Wire.read(); Wire.read(); // skip temp
  int16_t gx = (Wire.read() << 8) | Wire.read();
  int16_t gy = (Wire.read() << 8) | Wire.read();

  float accRoll  = atan2((float)ay, (float)az) * 180.0f / PI;
  float accPitch = atan2(-(float)ax, sqrt((float)ay * ay + (float)az * az)) * 180.0f / PI;

  float gxRate = (gx / 131.0f) - gyroBiasX;
  float gyRate = (gy / 131.0f) - gyroBiasY;

  roll  = 0.96f * (roll + gxRate * dt) + 0.04f * accRoll;
  pitch = 0.96f * (pitch + gyRate * dt) + 0.04f * accPitch;

  static unsigned long lastSend = 0;
  if (millis() - lastSend >= 20) {
    lastSend = millis();
    char payload[32];
    snprintf(payload, sizeof(payload), "%.1f,%.1f\n", roll, pitch);
    Serial.print(payload);

    if (deviceConnected) {
      pTxCharacteristic->setValue((uint8_t*)payload, strlen(payload));
      pTxCharacteristic->notify();
    }
  }
}
