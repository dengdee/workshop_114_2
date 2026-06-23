#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"

MAX30105 sensor;

#define BUFFER_SIZE 100

uint32_t irBuffer[BUFFER_SIZE];
uint32_t redBuffer[BUFFER_SIZE];

int32_t spo2;
int8_t spo2Valid;

int32_t heartRate;
int8_t hrValid;

int bufferIndex = 0;

void setup() {
  Serial.begin(115200);

  // ESP32-C3 I2C 腳位（可改）
  Wire.begin(2, 3);

  if (!sensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found!");
    while (1);
  }

  // 初始化感測器
  sensor.setup();
  sensor.setPulseAmplitudeRed(0x1F);
  sensor.setPulseAmplitudeIR(0x1F);

  Serial.println("Place finger on sensor...");
}

void loop() {

  // 等待資料
  while (!sensor.available()) {
    sensor.check();
  }

  redBuffer[bufferIndex] = sensor.getRed();
  irBuffer[bufferIndex] = sensor.getIR();

  sensor.nextSample();
  bufferIndex++;

  // 收集滿 100 筆再計算
  if (bufferIndex >= BUFFER_SIZE) {
    bufferIndex = 0;

    maxim_heart_rate_and_oxygen_saturation(
      irBuffer,
      BUFFER_SIZE,
      redBuffer,
      &spo2,
      &spo2Valid,
      &heartRate,
      &hrValid
    );

    // ===== Serial Output =====
    if (hrValid)
      Serial.print("Heart Rate: "), Serial.print(heartRate), Serial.print(" BPM");
    else
      Serial.print("Heart Rate: --");

    if (spo2Valid)
      Serial.print(" | SpO2: "), Serial.print(spo2), Serial.println(" %");
    else
      Serial.println(" | SpO2: --");

  }

  delay(10);
}