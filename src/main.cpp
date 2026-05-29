#include <Arduino.h>
#include <ArduinoModbus.h>

#define BAUDRATE 9600

#define SLAVE_ID 2

#define ANALOG_IN_1 A0
#define ANALOG_IN_2 A1
#define ANALOG_OUT_1 5
#define ANALOG_OUT_2 6

#define REGISTER_FMAX 999

uint16_t analog_in_1, analog_in_2;
uint8_t register_1, register_2;

float mapfloat(float x, long in_min, long in_max, long out_min, long out_max)
{
  return (float)(x - in_min) * (float)(out_max - out_min) / (float)((float)(in_max - in_min) + out_min);
}

int mapint(float x, long in_min, long in_max, long out_min, long out_max)
{
  return (int)((float)(x - in_min) * (float)(out_max - out_min) / (float)((float)(in_max - in_min) + out_min));
}

void setup()
{
  Serial.begin(9600);
  while (!Serial)
    ;

  if (!ModbusRTUServer.begin(SLAVE_ID, BAUDRATE))
  {
    Serial.println("Failed to start Modbus RTU Server!");
    while (1)
      ;
  }

  ModbusRTUServer.configureHoldingRegisters(0x00, 4);
}

void loop()
{
  // poll for Modbus RTU requests
  ModbusRTUServer.poll();

  analog_in_1 = analogRead(ANALOG_IN_1);
  analog_in_2 = analogRead(ANALOG_IN_2);

  ModbusRTUServer.holdingRegisterWrite(0x00, analog_in_1);
  ModbusRTUServer.holdingRegisterWrite(0x01, analog_in_2);

  // read the current value of the coil
  uint32_t raw_register_1 = ModbusRTUServer.holdingRegisterRead(0x02);
  uint32_t raw_register_2 = ModbusRTUServer.holdingRegisterRead(0x03);

  register_1 = mapint(raw_register_1, 0, UINT32_MAX, 0, UINT8_MAX);
  register_2 = mapint(raw_register_2, 0, UINT32_MAX, 0, UINT8_MAX);

  analogWrite(ANALOG_OUT_1, register_1);
  analogWrite(ANALOG_OUT_2, register_2);
}
