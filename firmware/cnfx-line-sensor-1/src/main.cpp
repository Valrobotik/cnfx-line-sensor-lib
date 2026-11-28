#include <Arduino.h>

#include <cnfx_can/cnfx_can.h>
#include <cnfx_line_sensor/messages.h>

#include "adc_sync.h"
#include "pins.h"

using cnfx::can::CanController;
using cnfx::can::read_node_id;
using cnfx::line::t_config;
using cnfx::line::t_raw;

static constexpr uint16_t DEFAULT_MODULATION_HZ = 1000;
static constexpr uint8_t DEFAULT_LED_DUTY = 0;
static constexpr uint16_t DEFAULT_REFRESH_HZ = 50;

CanController can;
static uint8_t node_id;
static uint16_t refresh_hz = DEFAULT_REFRESH_HZ;
static uint32_t last_send_ms = 0;

static void on_config(const t_config& configuration) {
  if (configuration.node != node_id) {
    return;
  }

  refresh_hz = constrain(configuration.refresh_hz, 1, 200);
  adc_sync_set(configuration.modulation_hz, configuration.led_duty);
  last_send_ms = millis();
}

static void send_sensor(uint8_t sensor, uint16_t value) {
  t_raw message = {};
  message.node = node_id;
  message.sensor = sensor;
  message.value = value;
  can.send(message);
}

static void send_all_sensors() {
  uint16_t values[10];
  adc_sync_read(values);

  send_sensor(0, values[0]);
  send_sensor(1, values[1]);
  send_sensor(2, values[2]);
  send_sensor(3, values[3]);
  send_sensor(4, values[4]);
  send_sensor(5, values[5]);
  send_sensor(6, values[6]);
  send_sensor(7, values[7]);
  send_sensor(8, values[8]);
  send_sensor(9, values[9]);
}

void setup() {
  can.begin();

  node_id = read_node_id(SEL_0_PIN, SEL_1_PIN, SEL_2_PIN);

  adc_sync_begin(DEFAULT_MODULATION_HZ, DEFAULT_LED_DUTY);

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
