#pragma once

#include <cnfx_can/can_controller.h>

#include "messages.h"

namespace cnfx {
namespace line {

struct Reading {
  uint16_t ls1 = 0;
  uint16_t ls2 = 0;
  uint16_t ls3 = 0;
  uint16_t ls4 = 0;
  uint16_t ls5 = 0;
  uint16_t ls6 = 0;
  uint16_t ls7 = 0;
  uint16_t ls8 = 0;
  uint16_t ls9 = 0;
  uint16_t ls10 = 0;
};

class LineSensor {
 public:
  LineSensor(can::CanController& can, uint8_t node);
  LineSensor(const LineSensor&) = delete;
  LineSensor& operator=(const LineSensor&) = delete;

  bool begin();
  const Reading& reading() const;

  bool configure(uint8_t led_duty, uint16_t modulation_hz,
                 uint16_t refresh_hz);

 private:
  static constexpr uint8_t MAX_SENSORS = 4;

  static void on_raw(const t_raw& msg);

  static LineSensor* sensors_[MAX_SENSORS];
  static uint8_t sensor_count_;
  static bool handler_registered_;

  can::CanController* can_;
  uint8_t node_;
  Reading reading_;
};

}  // namespace line
}  // namespace cnfx
