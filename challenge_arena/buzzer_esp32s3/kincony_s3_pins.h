// Mapa completo de pines de la KinCony S3 (ESP32-S3 + W5500).
// Todos los pines de la placa están definidos aquí. El firmware usa:
//   - A1..A4 para los botones
//   - el W5500 para la conexión por LAN
//   - GPIO10..14 para los LEDs y el zumbador
// El resto queda definido pero libre, por si lo quieres usar después.
#pragma once

// ---- Entradas analógicas (botones de los jugadores) ----
#define ANALOG_A1  7
#define ANALOG_A2  6
#define ANALOG_A3  5
#define ANALOG_A4  4

// ---- Ethernet W5500 (conexión por LAN) ----
#define ETH_CLK_PIN   43
#define ETH_MOSI_PIN  44
#define ETH_MISO_PIN  42
#define ETH_CS_PIN    41
#define ETH_INT_PIN   2
#define ETH_RST_PIN   1

// ---- 1-Wire (sensores de temperatura, p. ej. DS18B20) ----
#define TEM1_PIN  8
#define TEM2_PIN  40

// ---- I2C ----
#define I2C_SDA_PIN  39
#define I2C_SCL_PIN  38

// ---- RS485 ----
#define RS485_RXD_PIN  15
#define RS485_TXD_PIN  16

// ---- Módulo 4G ----
#define G4_RXD_PIN  17
#define G4_TXD_PIN  18

// ---- Receptor RF 433 MHz ----
#define RF433_PIN  9

// ---- GPIO libres en la placa ----
#define FREE_GPIO10  10
#define FREE_GPIO11  11
#define FREE_GPIO12  12
#define FREE_GPIO13  13
#define FREE_GPIO14  14
#define FREE_GPIO21  21
#define FREE_GPIO47  47
#define FREE_GPIO48  48
