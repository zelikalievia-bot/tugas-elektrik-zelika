#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define PIN_THR 34
#define PIN_BUZZER 25
Adafruit_SSD1306 oled(128, 64, &Wire, -1);

const float V_NOM = 48.0f, R_INT = 0.15f, I_MAX = 30.0f;
float thr = 0.0f, filt = 0.0f, arus = 0.0f, vBatt = V_NOM, daya = 0.0f, soc = 100.0f;
bool bahaya = false;
unsigned long tSebelumnya = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  analogReadResolution(12);
  Wire.begin(21, 22);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
}

void loop() {
  if (millis() - tSebelumnya < 100) return;
  tSebelumnya = millis();

  // 1. Baca throttle + filter noise & deadzone
  filt += (analogRead(PIN_THR) - filt) * 0.25f;
  thr = filt * 100.0f / 4095.0f;
  if (thr < 3.0f) thr = 0.0f;
  if (thr > 97.0f) thr = 100.0f;

  // 2. Hitung arus (dengan derating), tegangan sag, daya, dan SoC
  float targetI = (thr / 100.0f) * I_MAX;
  if (bahaya && targetI > 24.0f) targetI = 24.0f;

  arus += (targetI - arus) * 0.15f;
  if (thr == 0.0f && arus < 0.1f) arus = 0.0f;

  vBatt = V_NOM - arus * R_INT;
  daya = vBatt * arus;
  soc -= arus * 0.002f;
  if (soc < 0.0f) soc = 0.0f;

  // 3. Hysteresis proteksi (nyala >25 A, mati <22 A)
  if (arus > 25.0f) bahaya = true;
  if (arus < 22.0f) bahaya = false;

  // 4. Alarm buzzer
  if (bahaya && (millis() / 200) % 2 == 0) tone(PIN_BUZZER, 2200);
  else noTone(PIN_BUZZER);

  // 5. Tampil OLED & log CSV
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.printf("THR:%d%% SoC:%d%%\nV:%.1fV I:%.1fA\nP:%.0fW\n%s",
              (int)thr, (int)soc, vBatt, arus, daya,
              bahaya ? "OVER! DERATE" : "AMAN");
  oled.display();

  Serial.printf("%lu,%.1f,%.1f,%.1f,%.0f,%.1f,%s\n",
                tSebelumnya, thr, arus, vBatt, daya, soc, bahaya ? "OVER" : "OK");
}