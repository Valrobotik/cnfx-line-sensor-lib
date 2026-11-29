#pragma once

// Old MHADB line sensor board: ten QRE1113 sensors on the STM32 ADC pins.
#define LS1_PIN PA0
#define LS2_PIN PA1
#define LS3_PIN PA2
#define LS4_PIN PA3
#define LS5_PIN PA4
#define LS6_PIN PA5
#define LS7_PIN PA6
#define LS8_PIN PA7
#define LS9_PIN PB0
#define LS10_PIN PB1

#define RGB_1_PIN PB12
#define RGB_2_PIN PB13

// UART2 uses PA2/PA3 by default, which are LS3/LS4 on this board.
// Do not enable Serial.
