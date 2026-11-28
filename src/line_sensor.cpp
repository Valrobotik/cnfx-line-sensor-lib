#include "cnfx_line_sensor/line_sensor.h"

namespace cnfx {
namespace line {

LineSensor* LineSensor::sensors_[MAX_SENSORS] = {};
uint8_t LineSensor::sensor_count_ = 0;
bool LineSensor::handler_registered_ = false;

LineSensor::LineSensor(can::CanController& can, uint8_t node)
    : can_(&can), node_(node) {}

bool LineSensor::begin() {
  for (uint8_t i = 0; i < sensor_count_; ++i) {
    if (sensors_[i] == this) {
      return true;
    }
    if (sensors_[i]->node_ == node_) {
      return false;
    }
  }

  if (sensor_count_ >= MAX_SENSORS) {
    return false;
  }

  if (!handler_registered_) {
    if (!can_->register_handler<t_raw>(&LineSensor::on_raw)) {
      return false;
    }
    handler_registered_ = true;
  }

  sensors_[sensor_count_++] = this;
  return true;
}

const Reading& LineSensor::reading() const { return reading_; }

bool LineSensor::configure(uint8_t led_duty, uint16_t modulation_hz,
                           uint16_t refresh_hz) {
  t_config config = {};
  config.node = node_;
  config.led_duty = led_duty;
  config.modulation_hz = modulation_hz;
  config.refresh_hz = refresh_hz;
  return can_->send(config);
}

void LineSensor::on_raw(const t_raw& msg) {
  for (uint8_t i = 0; i < sensor_count_; ++i) {
    LineSensor* sensor = sensors_[i];
    if (sensor->node_ != msg.node) {
      continue;
    }

    switch (msg.sensor) {
      case 0:
        sensor->reading_.ls1 = msg.value;
        break;
      case 1:
        sensor->reading_.ls2 = msg.value;
        break;
      case 2:
        sensor->reading_.ls3 = msg.value;
        break;
      case 3:
        sensor->reading_.ls4 = msg.value;
        break;
      case 4:
        sensor->reading_.ls5 = msg.value;
        break;
      case 5:
        sensor->reading_.ls6 = msg.value;
        break;
      case 6:
        sensor->reading_.ls7 = msg.value;
        break;
      case 7:
        sensor->reading_.ls8 = msg.value;
        break;
      case 8:
        sensor->reading_.ls9 = msg.value;
        break;
      case 9:
        sensor->reading_.ls10 = msg.value;
        break;
      default:
        break;
    }
    return;
  }
}

}  // namespace line
}  // namespace cnfx
