//
// Created by Brandon on 12/5/26.
//

#if !RGB_NATIVE

#include "MCP2515Driver.h"

namespace rgb::car {

auto MCP2515Driver::checkConnectionIsStillActive() -> bool {
  return mConnected;
}

auto MCP2515Driver::connect(BaudRate baudRate) -> bool {
  SPI::Start();

  if (mMcp2515.getIsInitialized()) {
    mConnected = true;
    return true;
  }

  mMcp2515.setConfigurationMode();
  mMcp2515.setSpiPins(mPinNumber.value);
  mMcp2515.setClockFrequency(static_cast<uint32_t>(mClockRate));
  mMcp2515.setSpiFrequency(5e6);

  if (!mMcp2515.init(static_cast<uint32_t>(baudRate), true)) {
    ERROR("Failed to initialize MCP2515 with baud %lu. Code: %X", static_cast<unsigned long>(baudRate),
          mMcp2515.getLastMCPError());
    return false;
  }

  mMcp2515.changeBaudRate(static_cast<uint32_t>(BaudRate::BAUD_100)); // Prime the system for the next change (bug in MCP2515 lib)
  if (!mMcp2515.changeBaudRate(static_cast<uint32_t>(baudRate))) {
    mMcp2515.deinit();
    return false;
  }

  mMcp2515.setMask(0, 0x7FF << 18);
  mMcp2515.setFilter(0, 0x7E8, false);
  mMcp2515.setFilter(1, 0x728, false);

  mMcp2515.setMask(1, 0x7FF << 18);
  mMcp2515.setFilter(2, 0x7E8, false);
  mMcp2515.setFilter(3, 0x728, false);
  mMcp2515.setFilter(4, 0x768, false);
  mMcp2515.setFilter(5, 0x768, false);

  mMcp2515.enableFilterMask(0);
  mMcp2515.enableFilterMask(1);

  mMcp2515.setNormalMode();

  mConnected = true;

  return true;
}

auto MCP2515Driver::send(u16 canId, u8 priority, DataBuffer data) -> bool {
  if (auto buffer = mMcp2515.check4FreeTransmitBuffer(); buffer != INVALID_BUFFER) {
    if (!mMcp2515.fillTransmitBuffer(buffer, canId, false, false, 8, data)) {
      ERROR("MCP2515 CAN ID %X Fill Buffer Error: %X", canId, mMcp2515.getLastMCPError());
      return false;
    }

    if (!mMcp2515.sendMessage(buffer, priority)) {
      ERROR("MCP2515 CAN ID %X Message Send Error: %X", canId, mMcp2515.getLastMCPError());
      return false;
    }

    return true;
  }

  return false;
}

auto MCP2515Driver::receive(ResponseMessage& response) -> bool {
  auto flags = mMcp2515.check4InterruptFlags() & BOTH_BUFFERS;
  if (!tryReceiveFromBuffer(flags, mNextBuffer, response)) {
    incrementBuffer(mNextBuffer);
    if (!tryReceiveFromBuffer(flags, mNextBuffer, response)) {
      return false;
    }
  }

  incrementBuffer(mNextBuffer);
  return true;
}

auto MCP2515Driver::tryReceiveFromBuffer(u8 flags, u8 buffer, ResponseMessage& response) -> bool {
  if (flags & asFlag(mNextBuffer)) {
    return mMcp2515.getAllFromReceiveBuffer(buffer, response.canId, response.extended, response.rtr, response.dlc, response.data);
  }
  return false;
}

}

#endif
