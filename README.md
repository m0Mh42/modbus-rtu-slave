# Modbus RTU Slave — LGT8F328P

Firmware for an LGT8F328P-based Modbus RTU slave over RS-485 (MAX485). Reads analog sensors and drives PWM actuators via Modbus holding registers.

## Hardware

| Component | Pin |
|-----------|-----|
| MAX485 RX | 10  |
| MAX485 TX | 11  |
| Analog In 1 | A0 |
| Analog In 2 | A1 |
| PWM Out 1 | 5   |
| PWM Out 2 | 6   |
| Discrete In 1 | A2 (INPUT_PULLUP) |
| Discrete In 2 | A3 (INPUT_PULLUP) |
| Slave ID bit 0 | 2 (INPUT_PULLUP, active low) |
| Slave ID bit 1 | 3 (INPUT_PULLUP, active low) |
| Slave ID bit 2 | 4 (INPUT_PULLUP, active low) |

Slave ID = inverted value of pins 2-4 (1-7). Default = 2 if all jumpers open.

## Modbus Holding Register Map

| Index | Name | Access | Description |
|-------|------|--------|-------------|
| 0 | ANALOG_IN_1 | R | Analog input A0 (0-1023) |
| 1 | ANALOG_IN_2 | R | Analog input A1 (0-1023) |
| 2 | STATUS | R | Bit 0: watchdog tripped |
| 3 | PWM_OUT_1 | R/W | PWM output 1 (0-999 → pin 5) |
| 4 | PWM_OUT_2 | R/W | PWM output 2 (0-999 → pin 6) |
| 5 | HEARTBEAT | R/W | Watchdog kick (write >0 every <5s) |
| 6 | CRC_ERRORS | R | CRC error counter |
| 7 | FRAME_ERRORS | R | Frame error counter |
| 8 | TIMEOUT_ERRORS | R | Timeout counter |
| 9 | BAUD_RATE | R | Configured baud rate (9600) |

## Modbus Discrete Input Map

| Index | Description |
|-------|-------------|
| 0 | Discrete In 1 (A2, active low) |
| 1 | Discrete In 2 (A3, active low) |

## Features

- Hardware-configurable slave ID (DIP jumpers, 1-7)
- Heartbeat watchdog — resets PWM outputs to 0 if master stops writing
- Modbus error tracking (CRC, frame, timeout counters)
- Automatic Modbus re-initialization after 10 consecutive errors
- Discrete inputs for limit switches / push buttons
- Non-blocking 100 Hz polling loop

## Build & Flash

```bash
# Build
pio run

# Upload
pio run --target upload

# Monitor
pio device monitor -b 9600

# Run tests
pio test -e test
```

## Dependencies

All vendored under `lib/`:
- ModbusADU v1.0.2
- ModbusRTUComm v1.3.2
- ModbusSlaveLogic v1.0.1
- ModbusRTUSlave v3.1.2
