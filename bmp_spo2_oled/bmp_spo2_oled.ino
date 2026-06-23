#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"

// ===== OLED =====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ===== Sensor =====
MAX30105 sensor;

#define BUFFER_SIZE 100

uint32_t irBuffer[BUFFER_SIZE];
uint32_t redBuffer[BUFFER_SIZE];

int bufferIndex = 0;

// ===== Output =====
int32_t spo2;
int8_t spo2Valid;

int32_t heartRate;
int8_t hrValid;

// ===== Display =====
int displaySpO2 = 0;
int displayHR = 0;

// ===== graph =====
int graphX = 0;
int lastY = 32;

byte displayCounter = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("ESP32-C3 MAX30102 Start");

  Wire.begin(2, 3);

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED fail");
    while (1);
  }

  display.clearDisplay();
  display.display();

  // MAX30102
  if (!sensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 FAIL");
    while (1);
  }

  sensor.setup();
  sensor.setPulseAmplitudeRed(0x1F);
  sensor.setPulseAmplitudeIR(0x1F);

  Serial.println("Place finger...");
}

void loop() {

  // ===== 1. 讀取 sensor =====
  while (!sensor.available()) {
    sensor.check();
  }

  redBuffer[bufferIndex] = sensor.getRed();
  irBuffer[bufferIndex] = sensor.getIR();

  sensor.nextSample();
  bufferIndex++;

  // ===== 2. 畫波形（即時）=====
  long irValue = irBuffer[bufferIndex - 1];

  static long baseline = 0;
  baseline = baseline * 0.95 + irValue * 0.05;

  long ac = irValue - baseline;

  int y = 32 - ac / 20;
  y = constrain(y, 12, 63);

  if (graphX > 0) {
    display.drawLine(graphX - 1, lastY, graphX, y, SSD1306_WHITE);
  }

  lastY = y;
  graphX++;

  if (graphX >= SCREEN_WIDTH) {
    graphX = 0;
    display.fillRect(0, 12, 128, 52, SSD1306_BLACK);
  }

  // ===== 3. buffer 滿 → 計算 HR + SpO2 =====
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

    if (hrValid) displayHR = heartRate;
    if (spo2Valid) displaySpO2 = spo2;

    // Serial output
    if (hrValid)
      Serial.print("Heart Rate: "), Serial.print(heartRate), Serial.print(" BPM");
    else
      Serial.print("Heart Rate: --");

    if (spo2Valid)
      Serial.print(" | SpO2: "), Serial.print(spo2), Serial.println(" %");
    else
      Serial.println(" | SpO2: --");
  }

  // ===== 4. OLED 顯示 =====
  display.fillRect(0, 0, 128, 12, SSD1306_BLACK);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  if (irValue < 50000) {
    display.print("No Finger");
  } else {
    display.print("BPM:");
    display.print(displayHR);

    display.print(" SpO2:");
    display.print(displaySpO2);
    display.print("%");
  }

  // ===== 5. 降低 I2C 卡頓 =====
  displayCounter++;
  if (displayCounter >= 3) {
    display.display();
    displayCounter = 0;
  }

  delay(10);
}