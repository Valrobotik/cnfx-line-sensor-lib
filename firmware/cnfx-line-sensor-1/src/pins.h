#pragma once

#define SEL_0_PIN PB5
#define SEL_1_PIN PB6
#define SEL_2_PIN PB7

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

#define LED_PWM_PIN PA8

// Serial uses UART2 (PA2/PA3) by default, which are LS3/LS4 on this board.
// Do not enable Serial. Serial1 uses PA9/PA10 and is routed to J2.
