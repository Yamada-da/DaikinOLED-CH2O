#include "ze08_ch2o.h"
#include "esphome/core/log.h"

namespace esphome {
namespace ze08_ch2o {

static const char *const TAG = "ze08_ch2o";

static const uint8_t ZE08_SET_QA_MODE[] = {0xFF, 0x01, 0x78, 0x41, 0x00, 0x00, 0x00, 0x00, 0x46};
static const uint8_t ZE08_QUESTION[]    = {0xFF, 0x01, 0x86, 0x00, 0x00, 0x00, 0x00, 0x00, 0x79};
static constexpr uint32_t RESPONSE_TIMEOUT_MS = 1000;

void ZE08CH2OSensor::setup() {
  // 出厂默认是主动上传模式(1Hz)，切到问答模式。
  // 命令可能因模块未就绪而丢失，loop() 里的超时自愈会补发。
  this->send_qa_mode_();
}

void ZE08CH2OSensor::send_qa_mode_() {
  this->write_array(ZE08_SET_QA_MODE, sizeof(ZE08_SET_QA_MODE));
  this->flush();
}

void ZE08CH2OSensor::update() {
  // 非阻塞：只发查询，收帧交给 loop()
  if (this->awaiting_)  // 上一次查询尚未超时(update_interval<1s 才会发生)，跳过防止堆叠
    return;
  this->request_ms_ = millis();
  this->awaiting_ = true;
  this->write_array(ZE08_QUESTION, sizeof(ZE08_QUESTION));
  this->flush();
}

void ZE08CH2OSensor::loop() {
  // 逐字节喂入帧同步状态机：帧头FF -> 命令86 -> 收满9字节 -> 校验和
  while (this->available()) {
    uint8_t byte;
    if (!this->read_byte(&byte))
      break;

    if (this->pos_ == 0) {
      if (byte != 0xFF)
        continue;                     // 丢弃噪声/半截帧的残余字节，滑动寻找帧头
    } else if (this->pos_ == 1) {
      if (byte == 0xFF)
        continue;                     // 连续FF：把后一个当作真帧头
      if (byte != 0x86) {
        this->pos_ = 0;               // 不是数据帧，重新同步
        continue;
      }
    }
    this->buf_[this->pos_++] = byte;

    if (this->pos_ < 9)
      continue;
    this->pos_ = 0;                   // 收满一帧，复位状态机

    uint8_t sum = 0;
    for (int i = 1; i < 8; i++)
      sum += this->buf_[i];
    const uint8_t checksum = (uint8_t) (~sum + 1);
    if (this->buf_[8] != checksum) {
      ESP_LOGW(TAG, "Bad checksum: got 0x%02X, expected 0x%02X", this->buf_[8], checksum);
      continue;                       // 坏帧丢弃，状态机自动重新找帧头
    }

    const uint16_t ugm3 = (this->buf_[2] << 8) | this->buf_[3];
    const uint16_t ppb  = (this->buf_[6] << 8) | this->buf_[7];
    ESP_LOGD(TAG, "Received %u ug/m3, %u ppb", ugm3, ppb);
    if (this->ch2o_ppb_ != nullptr)
      this->ch2o_ppb_->publish_state(ppb);

    this->awaiting_ = false;
    this->timeout_count_ = 0;
    this->status_clear_warning();
  }

  // 非阻塞超时监督
  if (this->awaiting_ && millis() - this->request_ms_ > RESPONSE_TIMEOUT_MS) {
    this->awaiting_ = false;
    ESP_LOGW(TAG, "Timeout waiting for ZE08 response (%u/9 bytes received)", this->pos_);
    this->status_set_warning();
    if (++this->timeout_count_ >= 3) {
      // 连续3次无应答：模块可能掉回主动上传模式(上电时序/命令丢失)，补发模式切换
      this->timeout_count_ = 0;
      ESP_LOGW(TAG, "Re-sending Q&A mode command");
      this->send_qa_mode_();
    }
  }
}

void ZE08CH2OSensor::dump_config() {
  ESP_LOGCONFIG(TAG, "ZE08-CH2O:");
  LOG_SENSOR("  ", "Formaldehyde", this->ch2o_ppb_);
  this->check_uart_settings(9600);
}

}  // namespace ze08_ch2o
}  // namespace esphome