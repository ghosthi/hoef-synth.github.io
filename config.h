#pragma once

// ENABLES
#define DAC_ENABLED 1
#define CLK_GATE_ENABLED 1

// DAC
#define DAC_RESOLUTION (12)
#define MCP4725_VREF 5.0f

// I2C
#define I2C_CLOCK_FREQUENCY 400000 // frequencia em Hz do clock I2C
#define DAC_I2C_ADDR 0x60          // MCP4725A1: 0x62 (default) ou 0x63 (ADDR pin vinculado to VCC)
                                   // MCP4725A0: 0x60 ou 0x61
                                   // MCP4725A2: 0x64 ou 0x65

// PINS
#define PIN_CLOCK 26 // Clock
#define PIN_GATE 27  // Gate
#define SDA_PIN 21   // Numero da GPIO usado como SDA
#define SCL_PIN 22   // Numero da GPIO usado como SCL