#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- ตั้งค่าหน้าจอ OLED (128x64) ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
const int OLED_SDA = 23;
const int OLED_SCL = 22;

// --- กำหนดขา Water Sensor ---
const int SENSOR_POWER_PIN  = 25;
const int SENSOR_SIGNAL_PIN = 34;

// --- กำหนดขา LED 3 สี ---
const int LED_GREEN  = 18;
const int LED_YELLOW = 19;
const int LED_RED    = 21;

// --- กำหนดขา Buzzer (Low-Level Trigger) ---
const int BUZZER_PIN = 26;

// --- ค่า Calibrate (ปรับแก้ตามค่าจริงที่วัดได้) ---
int minWaterValue = 0;    // ค่าตอนเซ็นเซอร์แห้ง
int maxWaterValue = 2600; // ค่าตอนจุ่มน้ำถึงขีดสูงสุด

void setup() {
  Serial.begin(115200);

  // ปิดเสียง Buzzer ตอนเริ่มต้น (Low-Level Trigger: HIGH = ปิด)
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH);

  // เริ่มต้นจอ OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  pinMode(SENSOR_POWER_PIN, OUTPUT);
  digitalWrite(SENSOR_POWER_PIN, LOW);

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);
}

// ฟังก์ชันหยุดเสียงสำหรับ Low-Level Trigger
void stopBuzzer() {
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, HIGH); // ดึงขาเป็น HIGH เพื่อไม่ให้มีไฟรั่วไปเลี้ยงโมดูล
}

void loop() {
  // 1. อ่านค่า Water Sensor
  digitalWrite(SENSOR_POWER_PIN, HIGH);
  delay(10);
  int rawValue = analogRead(SENSOR_SIGNAL_PIN);
  digitalWrite(SENSOR_POWER_PIN, LOW);

  // 2. แปลงค่าเป็นเปอร์เซ็นต์ (0 - 100%)
  int waterPercent = map(rawValue, minWaterValue, maxWaterValue, 0, 100);
  waterPercent = constrain(waterPercent, 0, 100);

  // 3. ตรวจสอบเงื่อนไข 3 ช่วง
  String statusText = "";
  String oledStatus = "";
  bool isAlarm = false;

  if (waterPercent < 1) {
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, LOW);
    stopBuzzer();
    statusText = "LOW (Green)";
    oledStatus = "LOW";
  } 
  else if (waterPercent < 2) {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, HIGH);
    digitalWrite(LED_RED, LOW);
    stopBuzzer();
    statusText = "MEDIUM (Yellow)";
    oledStatus = "MEDIUM";
  } 
  else {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, HIGH);
    statusText = "HIGH (Red) - ALARM!";
    oledStatus = "HIGH!";
    isAlarm = true;
  }

  // 4. แสดงผลทาง Serial Monitor
  Serial.print("Raw: "); Serial.print(rawValue);
  Serial.print(" | Level: "); Serial.print(waterPercent);
  Serial.print("% | Status: "); Serial.println(statusText);

  // 5. แสดงผลบนหน้าจอ OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("WATER LEVEL MONITOR");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 18);
  display.print(waterPercent);
  display.print("%");

  display.setTextSize(1);
  display.setCursor(68, 18);
  display.print("ST: ");
  display.print(oledStatus);

  if (isAlarm) {
    display.setCursor(68, 28);
    display.print("[ALARM ON]");
  }

  display.drawRect(0, 42, 128, 12, SSD1306_WHITE);
  int barWidth = map(waterPercent, 0, 100, 0, 124);
  display.fillRect(2, 44, barWidth, 8, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print("Raw Value: ");
  display.print(rawValue);
  display.display();

  // 6. เล่นโทนเสียงเตือนในช่วงท้ายลูป (รวมเวลาประมาณ 1 วินาที)
  if (isAlarm) {
    // โทนที่ 1: ความถี่สูง 1318 Hz (โน้ต E6) พร้อมไฟแดงติด
    digitalWrite(LED_RED, HIGH);
    tone(BUZZER_PIN, 1318);
    delay(250);

    // โทนที่ 2: ความถี่ต่ำ 880 Hz (โน้ต A5) พร้อมไฟแดงดับ (กระพริบ)
    digitalWrite(LED_RED, LOW);
    tone(BUZZER_PIN, 880);
    delay(250);

    // โทนที่ 1 ซ้ำอีกรอบ
    digitalWrite(LED_RED, HIGH);
    tone(BUZZER_PIN, 1318);
    delay(250);

    // โทนที่ 2 ซ้ำอีกรอบ
    digitalWrite(LED_RED, LOW);
    tone(BUZZER_PIN, 880);
    delay(250);

    // หยุดเสียงชั่วคราวก่อนวนกลับไปอ่านค่าเซ็นเซอร์รอบใหม่
    stopBuzzer();
    digitalWrite(LED_RED, HIGH);
  } else {
    delay(1000);
  }
}