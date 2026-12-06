//
// Created by Brandon on 12/5/26.
//

#ifndef RGBCAR_CANDRIVER_H
#define RGBCAR_CANDRIVER_H

#include "BaudRate.h"
#include "CANMessages.h"

namespace rgb::car {
class CANDriver {
public:

  virtual auto connect(BaudRate baudRate) -> bool = 0;
  virtual auto disconnect() -> void = 0;
  virtual auto isConnected() const -> bool = 0;
  virtual auto checkConnectionIsStillActive() -> bool = 0;
  virtual auto send(u16 canId, u8 priority, DataBuffer data) -> bool = 0;
  virtual auto receive(ResponseMessage& response) -> bool = 0;

  CANDriver() = default;
  CANDriver(const CANDriver & rhs) = default;
  CANDriver(CANDriver && rhs)noexcept = default;
  CANDriver & operator=(const CANDriver & rhs) = default;
  CANDriver & operator=(CANDriver && rhs) noexcept = default;
  virtual~CANDriver() = default;
};


}

#endif //RGBCAR_CANDRIVER_H
