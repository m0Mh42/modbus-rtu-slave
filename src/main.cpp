#include <Arduino.h>
#include <SoftwareSerial.h>
#include <ModbusRTUSlave.h>

// Baudrate for MAX485 and USB Serial
#define BAUDRATE 9600

// Arduino Modbus slave id
#define SLAVE_ID 2

// HMI register maximum value which gets written on mcu
#define REGISTER_MAX 999

// Define MAX485 software serial pins
#define MAX485_RX A0 // Connects to RXD on the module
#define MAX485_TX A1 // Connects to TXD on the module

// Analog input and outputs to drives
#define ANALOG_IN_1 A0
#define ANALOG_IN_2 A1
#define ANALOG_OUT_1 5
#define ANALOG_OUT_2 6

// Create SoftwareSerial object
SoftwareSerial modbusSerial(MAX485_RX, MAX485_TX);

// Instantiate ModbusRTUSlave WITHOUT a TxEnable pin
ModbusRTUSlave modbus(modbusSerial);

// Analog inputs
uint16_t analog_in_1, analog_in_2;

// Define the number of Modbus registers we want to use
#define HOLDING_REGISTERS_COUNT 4
uint16_t holdingRegisters[HOLDING_REGISTERS_COUNT];

int mapint(float x, long in_min, long in_max, long out_min, long out_max)
{
  return (int)((float)(x - in_min) * (float)(out_max - out_min) / (float)((float)(in_max - in_min) + out_min));
}

void setup()
{
  Serial.begin(9600);
  Serial.println("Arduino Automatic Modbus RTU Slave Initializing...");

  // Configure holding registers
  modbus.configureHoldingRegisters(holdingRegisters, HOLDING_REGISTERS_COUNT);

  // Start the serial ports
  modbusSerial.begin(9600);
  modbus.begin(1, 9600); // Slave ID 1, 9600 Baud

  Serial.println("Slave Ready. Hardware automatic flow control active.");
}

void loop()
{
  // poll for Modbus RTU requests
  modbus.poll();

  // Read drive outputs
  analog_in_1 = analogRead(ANALOG_IN_1);
  analog_in_2 = analogRead(ANALOG_IN_2);
  holdingRegisters[0] = analog_in_1;
  holdingRegisters[1] = analog_in_2;

  // Write input register value to drive
  uint8_t register_1 = mapint(holdingRegisters[3], 0, REGISTER_MAX, 0, UINT8_MAX);
  uint8_t register_2 = mapint(holdingRegisters[4], 0, REGISTER_MAX, 0, UINT8_MAX);
  analogWrite(ANALOG_OUT_1, register_1);
  analogWrite(ANALOG_OUT_2, register_2);

  delay(100);
}
