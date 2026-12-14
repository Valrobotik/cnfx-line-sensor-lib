#pragma once

#include <cstdint>

// Starts the LED PWM on PA8 and the two timer-triggered ADC sequences.
// With modulation_hz == 0 the LED stays on and adc_sync_read() returns the raw
// ADC values. Otherwise it returns on-phase minus off-phase for each sensor.
void adc_sync_begin(uint16_t modulation_hz, uint8_t led_duty);
void adc_sync_set(uint16_t modulation_hz, uint8_t led_duty);
void adc_sync_read(uint16_t values[10]);
