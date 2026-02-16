// ===== ATTiny85 假負載設計 =====
// Clock Internal 8 MHz 
// 修正版 0.02

#include <Arduino.h>
#include <TM1637Display.h>

// === 腳位定義 ===
#define PWM_PIN PB0        // PB0 假負載，如 12V 55w 燈炮
#define ADC_PIN A2         // A2 = PB4
#define CLK PB2
#define DIO PB1

// === 分壓電阻 ===
#define R1 21700.0   // 依三用電表量到為主，約 22K
#define R2 4600.0    // 依三用電表量到為主，約 4.7K
float vDivider = (R2 / (R1 + R2)); // Voltage divider ratio

#define N_AVG 16

// === 電壓範圍 ===
#define V_BAT_LOW 13.2
#define V_BAT_HIGH 14.2

TM1637Display display(CLK, DIO);

float voltage = 0;
unsigned long lastDisplay = 0;
const unsigned long displayInterval = 300;
unsigned long lastAdc = 0;
const unsigned long adcInterval = 500;
// ================= SETUP =================
void setup() {   
    digitalWrite(PWM_PIN, HIGH);   // 先決定初始電位
    pinMode(PWM_PIN, OUTPUT);        
    delay(10);                    // 等穩定 (可選)
    analogWrite(PWM_PIN, 255);
    display.setBrightness(2);
    analogReference(DEFAULT); // 5V or VCC
    display.showNumberDec(8888);
    delay(500);
    
}
long readVcc() {
  ADMUX = _BV(MUX3) | _BV(MUX2);  // 選內部1.1V
  delay(2);                       // 等穩定
  ADCSRA |= _BV(ADSC);            // 開始轉換
  while (bit_is_set(ADCSRA, ADSC));
  long result = ADC;
  long vcc = 1125300L / result;   // 1.1*1024*1000
  return vcc; // mV
}
// ================= LOOP =================
void loop() {

    // ---- ADC + 控制 ----
    if (millis() - lastAdc >= adcInterval) {

        lastAdc = millis();

        long sum = 0;
        for (int i = 0; i < N_AVG; i++) {
            sum += analogRead(ADC_PIN);
        }
        int raw = sum / N_AVG;
        float vOut = (raw * 5.0) / 1024.0; // Assuming 5V VCC
        //long vcc = readVcc();
        //float vOut = (raw * vcc / 1000.0) / 1024.0;
        voltage = vOut / vDivider;
    }

    // ---- 顯示 ----
    if (millis() - lastDisplay >= displayInterval) {

        lastDisplay = millis();

        int display_val = (int)(voltage * 10);

        if (display_val > 9999) display_val = 9999;
        if (display_val < 0) display_val = 0;

        // 顯示 x.xV → 用小數點
        display.showNumberDec(display_val,false);
        if (voltage >= 13.6) {

            float pwm_f = (voltage - 13.6) * (255.0 / (14.4 - 13.6));
        
            if (pwm_f > 255) pwm_f = 255;
            if (pwm_f < 0) pwm_f = 0;
        
            int pwm = (int)pwm_f;
        
            analogWrite(PWM_PIN, 255 - pwm);
        
        } else {
            analogWrite(PWM_PIN, 255);
        }
    }
}
