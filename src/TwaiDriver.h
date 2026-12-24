//
// Created by Brandon on 12/5/26.
//

#ifndef RGBCAR_TWAIDRIVER_H
#define RGBCAR_TWAIDRIVER_H

#if !RGB_NATIVE

#include <Pin.h>

#include "CANDriver.h"

namespace rgb::car {
class TwaiDriver : public CANDriver {
public:
  TwaiDriver(Pin txPin, Pin rxPin)
    : mTxPin(txPin),
      mRxPin(rxPin) {
  }

  auto disconnect() -> void override { mConnected = false; }
  auto isConnected() const -> bool override { return mConnected; }
  auto checkConnectionIsStillActive() -> bool override;
  auto connect(BaudRate baudRate) -> bool override;
  auto send(u16 canId, u8 priority, DataBuffer data) -> bool override;
  auto receive(ResponseMessage& response) -> bool override;

private:
  Pin mTxPin;
  Pin mRxPin;
  bool mDriverInstalled{};
  bool mConnected{};
};
}

#endif

#endif //RGBCAR_TWAIDRIVER_H
