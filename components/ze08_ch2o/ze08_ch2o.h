#pragma once

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace ze08_ch2o {

class ZE08CH2OSensor : public PollingComponent, public uart::UARTDevice {
 public:
  ZE08CH2OSensor() : uart::UARTDevice(nullptr) {}

  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;

  void set_formaldehyde_sensor(sensor::Sensor *sensor) { this->ch2o_ppb_ = sensor; }

 protected:
  void send_qa_mode_();

  sensor::Sensor *ch2o_ppb_{nullptr};

  uint8_t buf_[9];            // 完整一帧: FF 86 + 6字节数据 + 校验和
  uint8_t pos_{0};            // 帧同步状态机：当前已收到的字节数
  bool awaiting_{false};      // 是否有查询在等待应答
  uint32_t request_ms_{0};    // 查询发出时刻
  uint8_t timeout_count_{0};  // 连续超时计数（用于自愈）
};

}  // namespace ze08_ch2o
}  // namespace esphome