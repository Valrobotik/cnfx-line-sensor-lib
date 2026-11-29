#include "leds.h"

#include <Arduino.h>
#include <FastLED.h>

#include "pins.h"

static CRGB leds_a[5];
static CRGB leds_b[5];

DEFINE_GRADIENT_PALETTE(heatmap_gp) {
  0, 0, 0, 0,
  128, 250, 15, 255,
  255, 15, 250, 255
};

static CRGBPalette16 heatmap = heatmap_gp;

// Original MHADB thresholds were 850 and 960 on a 10-bit ADC.
static constexpr uint16_t LED_MIN_VALUE = 3400;
static constexpr uint16_t LED_MAX_VALUE = 3840;

static void set_led_line(const uint16_t values[10]) {
  for (uint8_t i = 0; i < 10; ++i) {
    const uint16_t value = constrain(values[i], LED_MIN_VALUE, LED_MAX_VALUE);
    const uint8_t brightness =
        static_cast<uint8_t>(map(value, LED_MIN_VALUE, LED_MAX_VALUE, 0, 250));
    const CRGB color = ColorFromPalette(heatmap, brightness);

    switch (i) {
      case 0:
        leds_a[4] = color;
        break;
      case 1:
        leds_a[3] = color;
        break;
      case 2:
        leds_a[2] = color;
        break;
      case 3:
        leds_a[1] = color;
        break;
      case 4:
        leds_a[0] = color;
        break;
      case 5:
        leds_b[0] = color;
        break;
      case 6:
        leds_b[1] = color;
        break;
      case 7:
        leds_b[2] = color;
        break;
      case 8:
        leds_b[3] = color;
        break;
      case 9:
        leds_b[4] = color;
        break;
    }
  }
}

void leds_begin() {
  FastLED.addLeds<WS2812B, RGB_1_PIN, GRB>(leds_a, 5);
  FastLED.addLeds<WS2812B, RGB_2_PIN, GRB>(leds_b, 5);
  FastLED.setBrightness(30);
  FastLED.clear(true);
}

void leds_update(const uint16_t values[10]) {
  set_led_line(values);
  FastLED.show();
}
