//
// Created by Brandon on 12/5/26.
//

#ifndef RGBCAR_MCP2515DRIVER_H
#define RGBCAR_MCP2515DRIVER_H

#if !RGB_NATIVE

#include <RgbSPI.h>
#include <MCP2515.h>

#include "CANDriver.h"
#include "ClockRate.h"

namespace rgb::car {

class MCP2515Driver : public CANDriver {
  constexpr static auto INVALID_BUFFER = 0xFF;
  constexpr static auto BOTH_BUFFERS = 0x3u;
  constexpr static auto BUFFER_0_FLAG = 0x1;
  constexpr static auto BUFFER_1_FLAG = 0x2;
  constexpr static auto NEXT_BUFFER_MASK = 1;

public:

  explicit MCP2515Driver(PinNumber pinNumber, ClockRate clockRate) : mPinNumber{pinNumber}, mClockRate{clockRate} {}
  auto disconnect() -> void override { mConnected = false; }
  auto isConnected() const -> bool override { return mConnected; }

  auto checkConnectionIsStillActive() -> bool override;
  auto connect(BaudRate baudRate) -> bool override;
  auto send(u16 canId, u8 priority, DataBuffer data) -> bool override;
  auto receive(ResponseMessage& response) -> bool override;

private:
  MCP2515 mMcp2515{};
  PinNumber mPinNumber;
  ClockRate mClockRate;
  u8 mNextBuffer{};
  bool mConnected{};

  constexpr static auto incrementBuffer(u8& nextBuffer) -> void  { nextBuffer = (nextBuffer + 1) & NEXT_BUFFER_MASK; }
  constexpr static auto asFlag(u8 buffer) -> u8 { return buffer + 1; }

  auto tryReceiveFromBuffer(u8 flags, u8 buffer, ResponseMessage& response) -> bool ;
};

}

#endif

#endif //RGBCAR_MCP2515DRIVER_H
