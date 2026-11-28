#include "cnfx_line_sensor/line_sensor.h"

namespace cnfx {
namespace line {

LineSensor::LineSensor(can::CanController& can, uint8_t node)
    : can_(&can), node_(node) {}

bool LineSensor::begin() {
  if (registered_) {
    return true;
  }
  registered_ = can_->register_handler(this, &LineSensor::on_raw);
  return registered_;
}

const Reading& LineSensor::reading() const { return reading_; }

bool LineSensor::configure(uint8_t led_duty, uint16_t modulation_hz,
                           uint16_t refresh_hz) {
  t_config configuration = {};
  configuration.node = node_;
  configuration.led_duty = led_duty;
  configuration.modulation_hz = modulation_hz;
  configuration.refresh_hz = refresh_hz;
  return can_->send(configuration);
}

void LineSensor::on_raw(LineSensor* sensor, const t_raw& message) {
  if (message.node != sensor->node_) {
    return;
  }

  switch (message.sensor) {
    case 0:
      sensor->reading_.ls1 = message.value;
      break;
    case 1:
      sensor->reading_.ls2 = message.value;
      break;
    case 2:
      sensor->reading_.ls3 = message.value;
      break;
    case 3:
      sensor->reading_.ls4 = message.value;
      break;
    case 4:
      sensor->reading_.ls5 = message.value;
      break;
    case 5:
      sensor->reading_.ls6 = message.value;
      break;
    case 6:
      sensor->reading_.ls7 = message.value;
      break;
    case 7:
      sensor->reading_.ls8 = message.value;
      break;
    case 8:
      sensor->reading_.ls9 = message.value;
      break;
    case 9:
      sensor->reading_.ls10 = message.value;
      break;
    default:
      break;
  }
}

}  // namespace line
}  // namespace cnfx
