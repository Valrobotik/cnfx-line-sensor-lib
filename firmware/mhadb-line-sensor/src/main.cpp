#include <Arduino.h>

#include <cnfx_can/cnfx_can.h>
#include <cnfx_line_sensor/messages.h>

#include "pins.h"

using cnfx::can::CanController;
using cnfx::line::t_config;
using cnfx::line::t_raw;

#ifndef CNFX_NODE_ID
#define CNFX_NODE_ID 2
#endif

static constexpr uint8_t NODE_ID = CNFX_NODE_ID;
static constexpr uint16_t DEFAULT_REFRESH_HZ = 50;

CanController can;
static uint16_t refresh_hz = DEFAULT_REFRESH_HZ;
static uint32_t last_send_ms = 0;

static void on_config(const t_config& configuration) {
  if (configuration.node != NODE_ID) {
    return;
  }

  // The MHADB board has no modulated illumination. Only the refresh rate
  // applies; led_duty and modulation_hz are ignored.
  refresh_hz = constrain(configuration.refresh_hz, 1, 200);
  last_send_ms = millis();
}

static void send_sensor(uint8_t sensor, uint16_t value) {
  t_raw message = {};
  message.node = NODE_ID;
  message.sensor = sensor;
  message.value = value;
  can.send(message);
}

static void send_all_sensors() {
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
  analogReadResolution(12);

  can.begin();
  can.register_handler<t_config>(&on_config);
}

void loop() {
  can.poll();

  const uint32_t interval_ms = 1000UL / refresh_hz;
  if (millis() - last_send_ms >= interval_ms) {
    last_send_ms = millis();
    send_all_sensors();
  }
}
