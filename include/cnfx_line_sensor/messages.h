#pragma once

#include <cnfx_can/can_struct.h>

namespace cnfx {
namespace line {

constexpr uint8_t LIBRARY_ID = 2;
constexpr uint8_t RAW_MESSAGE_ID = 0;
constexpr uint8_t CONFIG_MESSAGE_ID = 1;

CAN_STRUCT(t_raw, cnfx::can::make_id(LIBRARY_ID, RAW_MESSAGE_ID),
  uint8_t node;
  uint8_t sensor;  // 0..9
  uint16_t value;  // 0..4095
);

CAN_STRUCT(t_config, cnfx::can::make_id(LIBRARY_ID, CONFIG_MESSAGE_ID),
  uint8_t node;
  uint8_t led_duty;
  uint16_t modulation_hz;  // 0 = constant on, otherwise 100..1000
  uint16_t refresh_hz;
);

}  // namespace line
}  // namespace cnfx
