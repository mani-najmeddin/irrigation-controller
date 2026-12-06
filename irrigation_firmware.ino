#include <LiquidCrystal.h>
#include <math.h>
#include "irrigation_logic.h"

const uint8_t SENSOR_PIN = A0;
const uint8_t RELAY_PIN = 7;
const uint8_t FAULT_LED_PIN = 8;
const uint8_t RESET_BUTTON_PIN = 2;

const bool RELAY_ACTIVE_LOW = true;

const int RAW_DRY = 620;
const int RAW_WET = 300;
const int RAW_MIN_VALID = 5;
const int RAW_MAX_VALID = 1018;

const uint8_t SAMPLES_PER_READING = 8;
const uint32_t SAMPLE_INTERVAL_MS = 500;

LiquidCrystal lcd(12, 11, 5, 4, 3, 6);

irrigation::Controller controller(irrigation::Config{
    30.0f,
    55.0f,
    600000UL,
    120000UL,
    2.0f});

uint32_t lastSampleMs = 0;

float readMoisture() {
    long sum = 0;
    for (uint8_t i = 0; i < SAMPLES_PER_READING; i++) {
        sum += analogRead(SENSOR_PIN);
        delay(2);
    }
    int raw = (int)(sum / SAMPLES_PER_READING);
    if (raw < RAW_MIN_VALID || raw > RAW_MAX_VALID) {
        return NAN;
    }
    float percent = (float)(RAW_DRY - raw) * 100.0f / (float)(RAW_DRY - RAW_WET);
    if (percent < 0.0f) percent = 0.0f;
    if (percent > 100.0f) percent = 100.0f;
    return percent;
}

void writePump(bool on) {
    bool level = RELAY_ACTIVE_LOW ? !on : on;
    digitalWrite(RELAY_PIN, level ? HIGH : LOW);
}

const char* stateText(const irrigation::Output& out) {
    if (out.state == irrigation::State::Watering) return "WATERING";
    if (out.state == irrigation::State::Idle) return "IDLE";
    if (out.fault == irrigation::FaultCode::SensorRange) return "SENSOR FAULT";
    return "NO WATER?";
}

void show(float moisture, const irrigation::Output& out) {
    char line[17];
    if (moisture != moisture) {
        snprintf(line, sizeof(line), "Moisture: ---   ");
    } else {
        snprintf(line, sizeof(line), "Moisture: %3d%%  ", (int)(moisture + 0.5f));
    }
    lcd.setCursor(0, 0);
    lcd.print(line);
    snprintf(line, sizeof(line), "%-16s", stateText(out));
    lcd.setCursor(0, 1);
    lcd.print(line);
}

void setup() {
    digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW);
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(FAULT_LED_PIN, OUTPUT);
    pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
    lcd.begin(16, 2);
}

void loop() {
    if (digitalRead(RESET_BUTTON_PIN) == LOW) {
        controller.reset();
    }

    uint32_t now = millis();
    if ((uint32_t)(now - lastSampleMs) >= SAMPLE_INTERVAL_MS) {
        lastSampleMs = now;
        float moisture = readMoisture();
        irrigation::Output out = controller.update(moisture, now);
        writePump(out.pump);
        digitalWrite(FAULT_LED_PIN, out.state == irrigation::State::Fault ? HIGH : LOW);
        show(moisture, out);
    }
}
