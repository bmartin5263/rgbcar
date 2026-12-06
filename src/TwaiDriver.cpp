//
// Created by Brandon on 12/5/26.
//

#if !RGB_NATIVE

#include "TwaiDriver.h"

#include <Assertions.h>
#include <driver/twai.h>

namespace rgb::car {

auto TwaiDriver::connect(BaudRate baudRate) -> bool {
  if (!mDriverInstalled) {
    auto generalConfig = twai_general_config_t {
      .mode = TWAI_MODE_NORMAL,
      .tx_io = static_cast<gpio_num_t>(digitalPinToGPIONumber(mTxPin.to<int8_t>())),
      .rx_io = static_cast<gpio_num_t>(digitalPinToGPIONumber(mRxPin.to<int8_t>())),
      .clkout_io = TWAI_IO_UNUSED,
      .bus_off_io = TWAI_IO_UNUSED,
      .tx_queue_len = 5,
      .rx_queue_len = 20,
      .alerts_enabled = TWAI_ALERT_NONE,
      .clkout_divider = 0,
      .intr_flags = ESP_INTR_FLAG_LEVEL1
    };

    twai_timing_config_t timingConfig;
    switch (baudRate) {
      case BaudRate::BAUD_100:
        timingConfig = TWAI_TIMING_CONFIG_100KBITS();
        break;
      case BaudRate::BAUD_125:
        timingConfig = TWAI_TIMING_CONFIG_125KBITS();
        break;
      case BaudRate::BAUD_250:
        timingConfig = TWAI_TIMING_CONFIG_250KBITS();
        break;
      case BaudRate::BAUD_500:
        timingConfig = TWAI_TIMING_CONFIG_500KBITS();
        break;
      default:
        ASSERT(false, "Unknown Baud Rate");
    }

    auto filterConfig = twai_filter_config_t TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (auto error = twai_driver_install(&generalConfig, &timingConfig, &filterConfig); error != ESP_OK) {
      ERROR("TWAI driver install failed: %s", esp_err_to_name(error));
      return false;
    }
    mDriverInstalled = true;
  }

  if (auto error = twai_start(); error != ESP_OK) {
    ERROR("TWAI start failed: %s", esp_err_to_name(error));
    return false;
  }

  mConnected = true;
  return mConnected;
}

auto TwaiDriver::checkConnectionIsStillActive() -> bool {
  twai_status_info_t status;
  if (auto error = twai_get_status_info(&status); error != ESP_OK) {
    ERROR("TWAI failed to get status: %s", esp_err_to_name(error));
    return false;
  }

  if (status.state == TWAI_STATE_RUNNING) {
    return true;
  }

  if (status.state == TWAI_STATE_BUS_OFF) {
    ERROR("TWAI Initiating Recovery");
    twai_initiate_recovery();
  }
  else if (status.state == TWAI_STATE_STOPPED) {
    ERROR("TWAI Stopped");
    disconnect();
  }

  return false;
}

auto TwaiDriver::send(u16 canId, u8 priority, DataBuffer data) -> bool {
  auto msg = twai_message_t{};
  msg.identifier = canId;
  msg.extd = 0;
  msg.data_length_code = 8;
  memcpy(msg.data, data, 8);

  if (auto err = twai_transmit(&msg, pdMS_TO_TICKS(10)); err != ESP_OK) {
    ERROR("TWAI CAN ID %X Message Send Error: %s", canId, esp_err_to_name(err));
    return false;
  }

  return true;
}

auto TwaiDriver::receive(ResponseMessage& response) -> bool {
  if (!mConnected) {
    return false;
  }

  auto wait = pdMS_TO_TICKS(10); // Wait up to 10 ms for the first frame, then drain the queue without blocking
  twai_message_t msg;
  if (twai_receive(&msg, wait) == ESP_OK) {
    response.canId = msg.identifier;
    response.extended = msg.extd;
    response.rtr = msg.rtr;
    response.dlc = msg.data_length_code;
    memcpy(response.data, msg.data, 8);
    return true;
  }
  return false;
}

}

#endif