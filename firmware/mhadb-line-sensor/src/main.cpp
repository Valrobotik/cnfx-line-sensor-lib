#include <Arduino.h>

#include <cnfx_can/cnfx_can.h>
#include <cnfx_line_sensor/messages.h>

#include "leds.h"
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

static uint16_t sensor_values[10];

static void read_sensors() {
  sensor_values[0] = analogRead(LS1_PIN);
  sensor_values[1] = analogRead(LS2_PIN);
  sensor_values[2] = analogRead(LS3_PIN);
  sensor_values[3] = analogRead(LS4_PIN);
  sensor_values[4] = analogRead(LS5_PIN);
  sensor_values[5] = analogRead(LS6_PIN);
  sensor_values[6] = analogRead(LS7_PIN);
  sensor_values[7] = analogRead(LS8_PIN);
  sensor_values[8] = analogRead(LS9_PIN);
  sensor_values[9] = analogRead(LS10_PIN);
}

static void send_all_sensors() {
  send_sensor(0, sensor_values[0]);
  send_sensor(1, sensor_values[1]);
  send_sensor(2, sensor_values[2]);
  send_sensor(3, sensor_values[3]);
  send_sensor(4, sensor_values[4]);
  send_sensor(5, sensor_values[5]);
  send_sensor(6, sensor_values[6]);
  send_sensor(7, sensor_values[7]);
  send_sensor(8, sensor_values[8]);
  send_sensor(9, sensor_values[9]);
}

void setup() {
  analogReadResolution(12);
  leds_begin();

  can.begin();
  can.register_handler<t_config>(&on_config);
}

void loop() {
  can.poll();

  const uint32_t interval_ms = 1000UL / refresh_hz;
  if (millis() - last_send_ms >= interval_ms) {
    last_send_ms = millis();
    read_sensors();
    send_all_sensors();
    leds_update(sensor_values);
  }
}
