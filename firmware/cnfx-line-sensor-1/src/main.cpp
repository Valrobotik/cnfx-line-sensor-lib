#include <Arduino.h>

#include <cnfx_can/cnfx_can.h>
#include <cnfx_line_sensor/messages.h>

#include "pins.h"

using cnfx::can::CanController;
using cnfx::can::read_node_id;
using cnfx::line::t_config;
using cnfx::line::t_raw;

// LEDs stay off until the controller sends a configuration frame.
static constexpr uint8_t DEFAULT_LED_DUTY = 0;
static constexpr uint16_t DEFAULT_MODULATION_HZ = 1000;
static constexpr uint16_t DEFAULT_REFRESH_HZ = 50;

CanController can;
static uint8_t node_id;
static uint8_t led_duty = DEFAULT_LED_DUTY;
static uint16_t modulation_hz = DEFAULT_MODULATION_HZ;
static uint16_t refresh_hz = DEFAULT_REFRESH_HZ;
static uint32_t last_send_ms = 0;

static void apply_led() {
  analogWriteFrequency(modulation_hz);
  analogWrite(LED_PWM_PIN, led_duty);
}

static void on_config(const t_config& config) {
  if (config.node != node_id) {
    return;
  }

  led_duty = config.led_duty;
  modulation_hz = constrain(config.modulation_hz, 100, 5000);
  refresh_hz = constrain(config.refresh_hz, 1, 200);
  apply_led();
  last_send_ms = millis();
}

static void send_sensor(uint8_t sensor, uint16_t value) {
  t_raw msg = {};
  msg.node = node_id;
  msg.sensor = sensor;
  msg.value = value;
  can.send(msg);
}

static void send_raw() {
  send_sensor(0, analogRead(LS1_PIN));
  send_sensor(1, analogRead(LS2_PIN));
  send_sensor(2, analogRead(LS3_PIN));
  send_sensor(3, analogRead(LS4_PIN));
  send_sensor(4, analogRead(LS5_PIN));
  send_sensor(5, analogRead(LS6_PIN));
  send_sensor(6, analogRead(LS7_PIN));
  send_sensor(7, analogRead(LS8_PIN));
  send_sensor(8, analogRead(LS9_PIN));
  send_sensor(9, analogRead(LS10_PIN));
}

void setup() {
  can.begin();

  node_id = read_node_id(SEL_0_PIN, SEL_1_PIN, SEL_2_PIN);

  analogReadResolution(12);
  pinMode(LED_PWM_PIN, OUTPUT);
  apply_led();

  can.register_handler<t_config>(&on_config);
}

void loop() {
  can.poll();

  const uint32_t interval_ms = 1000UL / refresh_hz;
  if (millis() - last_send_ms >= interval_ms) {
    last_send_ms = millis();
    send_raw();
  }
}
