#include <Arduino.h>

#include <cnfx_can/cnfx_can.h>
#include <cnfx_line_sensor/line_sensor.h>

using cnfx::can::CanController;
using cnfx::line::LineSensor;

static constexpr uint8_t LINE_NODE = 2;
static constexpr uint32_t PRINT_MS = 500;

CanController can;
LineSensor sensor(can, LINE_NODE);

static uint32_t last_print_ms = 0;

void setup() {
  Serial.begin(115200);

  // CB-1 CAN pins: RX = GPIO47, TX = GPIO48.
  if (!can.begin(GPIO_NUM_47, GPIO_NUM_48)) {
    Serial.println("CAN init failed");
  }
  if (!sensor.begin()) {
    Serial.println("line sensor init failed");
  }
  if (!sensor.configure(255, 1000, 50)) {
    Serial.println("line sensor config failed");
  }
}

void loop() {
  can.poll();

  const cnfx::line::Reading& r = sensor.reading();
  if (millis() - last_print_ms >= PRINT_MS) {
    last_print_ms = millis();
    Serial.print(r.ls1);
    Serial.print(' ');
    Serial.print(r.ls2);
    Serial.print(' ');
    Serial.print(r.ls3);
    Serial.print(' ');
    Serial.print(r.ls4);
    Serial.print(' ');
    Serial.print(r.ls5);
    Serial.print(' ');
    Serial.print(r.ls6);
    Serial.print(' ');
    Serial.print(r.ls7);
    Serial.print(' ');
    Serial.print(r.ls8);
    Serial.print(' ');
    Serial.print(r.ls9);
    Serial.print(' ');
    Serial.println(r.ls10);
  }
}
