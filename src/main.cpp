#include <Arduino.h>
#include <SoftwareSerial.h>
#include <ModbusRTUSlave.h>

// ===== Communication =====
#define BAUDRATE 9600

// ===== Slave ID DIP jumpers =====
#define SLAVE_ID_PIN1 2
#define SLAVE_ID_PIN2 3
#define SLAVE_ID_PIN3 4
#define SLAVE_ID_DEFAULT 2

// ===== MAX485 SoftwareSerial pins =====
#define MAX485_RX 10
#define MAX485_TX 11

// ===== Analog inputs (sensors) =====
#define ANALOG_IN_1 A0
#define ANALOG_IN_2 A1

// ===== PWM outputs (drives) =====
#define ANALOG_OUT_1 5
#define ANALOG_OUT_2 6

// ===== Discrete inputs (limit switches, buttons) =====
#define DISCRETE_IN_1 A2
#define DISCRETE_IN_2 A3

// ===== HMI register maximum value =====
#define REGISTER_MAX 999

// ===== Modbus Holding Register Map =====
// Index  Name                  Access  Description
// 0      ANALOG_IN_1           R       Analog input A0 value (0-1023)
// 1      ANALOG_IN_2           R       Analog input A1 value (0-1023)
// 2      STATUS                R       Status bits: bit0=watchdog
// 3      PWM_OUT_1             R/W     PWM output 1 target (0-999 → pin 5)
// 4      PWM_OUT_2             R/W     PWM output 2 target (0-999 → pin 6)
// 5      HEARTBEAT             R/W     Watchdog kick (write >0 periodically)
// 6      CRC_ERRORS            R       Modbus CRC error counter
// 7      FRAME_ERRORS          R       Modbus frame error counter
// 8      TIMEOUT_ERRORS        R       Modbus timeout counter
// 9      BAUD_RATE             R       Reflects configured baud rate
#define REG_ANALOG_IN_1     0
#define REG_ANALOG_IN_2     1
#define REG_STATUS          2
#define REG_PWM_OUT_1       3
#define REG_PWM_OUT_2       4
#define REG_HEARTBEAT       5
#define REG_CRC_ERRORS      6
#define REG_FRAME_ERRORS    7
#define REG_TIMEOUT_ERRORS  8
#define REG_BAUD_INDICATOR  9
#define HOLDING_REGISTERS_COUNT 10

// Status register bits
#define STATUS_WATCHDOG 0

// ===== Watchdog =====
#define WATCHDOG_TIMEOUT_MS 5000

// ===== Error recovery =====
#define MAX_CONSECUTIVE_ERRORS 10

// ===== Sampling intervals =====
#define ANALOG_READ_INTERVAL_MS 50

// ===== Global objects =====
SoftwareSerial modbusSerial(MAX485_RX, MAX485_TX);
ModbusRTUSlave modbus(modbusSerial);

// ===== Global state =====
uint16_t analog_in_1 = 0;
uint16_t analog_in_2 = 0;
uint8_t slave_id = 0;
uint16_t holdingRegisters[HOLDING_REGISTERS_COUNT] = {0};
bool discreteInputs[2] = {false, false};

// Diagnostics
uint16_t crcErrorCount = 0;
uint16_t frameErrorCount = 0;
uint16_t timeoutErrorCount = 0;
uint8_t consecutiveErrors = 0;

// Watchdog state
unsigned long lastHeartbeatMs = 0;
bool watchdogTripped = false;

// Timing
unsigned long lastAnalogReadMs = 0;

long mapint(float x, long in_min, long in_max, long out_min, long out_max)
{
    if (in_max <= in_min) return out_min;
    return (long)((x - in_min) * (float)(out_max - out_min) / (float)(in_max - in_min) + out_min);
}

void readSlaveId()
{
    slave_id = 0;
    pinMode(SLAVE_ID_PIN1, INPUT_PULLUP);
    pinMode(SLAVE_ID_PIN2, INPUT_PULLUP);
    pinMode(SLAVE_ID_PIN3, INPUT_PULLUP);
    if (!digitalRead(SLAVE_ID_PIN1)) slave_id |= 1;
    if (!digitalRead(SLAVE_ID_PIN2)) slave_id |= 2;
    if (!digitalRead(SLAVE_ID_PIN3)) slave_id |= 4;
    if (slave_id == 0) slave_id = SLAVE_ID_DEFAULT;
}

void setup()
{
    Serial.begin(BAUDRATE);
    Serial.println(F("Modbus RTU Slave initializing..."));

    readSlaveId();

    modbus.configureHoldingRegisters(holdingRegisters, HOLDING_REGISTERS_COUNT);
    modbus.configureDiscreteInputs(discreteInputs, 2);

    modbusSerial.begin(BAUDRATE);
    modbus.begin(slave_id, BAUDRATE);

    analogWrite(ANALOG_OUT_1, 0);
    analogWrite(ANALOG_OUT_2, 0);

    pinMode(DISCRETE_IN_1, INPUT_PULLUP);
    pinMode(DISCRETE_IN_2, INPUT_PULLUP);

    holdingRegisters[REG_BAUD_INDICATOR] = BAUDRATE;

    Serial.print(F("Slave ID: "));
    Serial.println(slave_id);
    Serial.println(F("Ready."));
}

void checkWatchdog()
{
    unsigned long now = millis();
    if (lastHeartbeatMs > 0 && (now - lastHeartbeatMs > WATCHDOG_TIMEOUT_MS)) {
        if (!watchdogTripped) {
            watchdogTripped = true;
            holdingRegisters[REG_STATUS] |= (1 << STATUS_WATCHDOG);
            analogWrite(ANALOG_OUT_1, 0);
            analogWrite(ANALOG_OUT_2, 0);
            Serial.println(F("WDT: outputs reset to 0"));
        }
    }
}

void handleModbusErrors()
{
    if (consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
        Serial.println(F("Too many errors, re-initializing Modbus..."));
        modbusSerial.end();
        modbusSerial.begin(BAUDRATE);
        modbus.begin(slave_id, BAUDRATE);
        consecutiveErrors = 0;
        crcErrorCount = 0;
        frameErrorCount = 0;
        timeoutErrorCount = 0;
    }
}

void loop()
{
    unsigned long loopStart = millis();
    unsigned long now = loopStart;

    // --- Modbus polling ---
    bool polled = modbus.poll();

    if (polled) {
        if (consecutiveErrors > 0) consecutiveErrors--;

        if (holdingRegisters[REG_HEARTBEAT] > 0) {
            lastHeartbeatMs = now;
            if (watchdogTripped) {
                watchdogTripped = false;
                holdingRegisters[REG_STATUS] &= ~(1 << STATUS_WATCHDOG);
                Serial.println(F("WDT: cleared"));
            }
        }
    } else {
        ModbusRTUCommError err = modbus.lastError();
        if (err == MODBUS_RTU_COMM_CRC_ERROR) { crcErrorCount++; consecutiveErrors++; }
        else if (err == MODBUS_RTU_COMM_FRAME_ERROR) { frameErrorCount++; consecutiveErrors++; }
    }

    holdingRegisters[REG_CRC_ERRORS] = crcErrorCount;
    holdingRegisters[REG_FRAME_ERRORS] = frameErrorCount;
    holdingRegisters[REG_TIMEOUT_ERRORS] = timeoutErrorCount;

    // --- Non-blocking analog + discrete reads ---
    if (now - lastAnalogReadMs >= ANALOG_READ_INTERVAL_MS) {
        lastAnalogReadMs = now;
        analog_in_1 = analogRead(ANALOG_IN_1);
        analog_in_2 = analogRead(ANALOG_IN_2);
        holdingRegisters[REG_ANALOG_IN_1] = analog_in_1;
        holdingRegisters[REG_ANALOG_IN_2] = analog_in_2;

        discreteInputs[0] = !digitalRead(DISCRETE_IN_1);
        discreteInputs[1] = !digitalRead(DISCRETE_IN_2);
    }

    // --- PWM outputs (clamped) ---
    uint8_t pwm_1 = constrain(mapint(holdingRegisters[REG_PWM_OUT_1], 0, REGISTER_MAX, 0, 255), 0, 255);
    uint8_t pwm_2 = constrain(mapint(holdingRegisters[REG_PWM_OUT_2], 0, REGISTER_MAX, 0, 255), 0, 255);
    analogWrite(ANALOG_OUT_1, pwm_1);
    analogWrite(ANALOG_OUT_2, pwm_2);

    // --- Watchdog ---
    checkWatchdog();

    // --- Error recovery ---
    handleModbusErrors();

    // --- Maintain loop rate ---
    unsigned long elapsed = millis() - loopStart;
    if (elapsed < 10) delay(10 - elapsed);
}
