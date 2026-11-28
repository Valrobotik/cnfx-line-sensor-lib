#include "cnfx_line_sensor/line_sensor.h"

namespace cnfx {
namespace line {

LineSensor* LineSensor::instance_ = nullptr;

LineSensor::LineSensor(can::CanController& can, uint8_t node)
    : can_(&can), node_(node) {}

bool LineSensor::begin() {
  if (instance_ != nullptr && instance_ != this) {
    return false;
  }
  instance_ = this;
  return can_->register_handler<t_raw>(&LineSensor::on_raw);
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
  if (instance_ == nullptr || msg.node != instance_->node_) {
    return;
  }

  switch (msg.sensor) {
    case 0:
      instance_->reading_.ls1 = msg.value;
      break;
    case 1:
      instance_->reading_.ls2 = msg.value;
      break;
    case 2:
      instance_->reading_.ls3 = msg.value;
      break;
    case 3:
      instance_->reading_.ls4 = msg.value;
      break;
    case 4:
      instance_->reading_.ls5 = msg.value;
      break;
    case 5:
      instance_->reading_.ls6 = msg.value;
      break;
    case 6:
      instance_->reading_.ls7 = msg.value;
      break;
    case 7:
      instance_->reading_.ls8 = msg.value;
      break;
    case 8:
      instance_->reading_.ls9 = msg.value;
      break;
    case 9:
      instance_->reading_.ls10 = msg.value;
      break;
    default:
      return;
  }
}

}  // namespace line
}  // namespace cnfx
