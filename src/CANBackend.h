//
// Created by Brandon on 7/26/26.
//

#ifndef RGBLIB_CANMODULE_H
#define RGBLIB_CANMODULE_H

#if !RGB_NATIVE

#include <Clock.h>
#include <span.hpp>
#include <Log.h>
#include <RgbSPI.h>

#include "Types.h"
#include "VehicleBackend.h"
#include "CANDriver.h"
#include "CANParameter.h"
#include "CANEcu.h"
#include "BaudRate.h"

namespace rgb::car {

template <typename Vehicle = VehicleImpl>
class CANBackend : public VehicleBackend<Vehicle> {
public:

  constexpr static auto BOTH_BUFFERS = 0x3;
  constexpr static auto BUFFER_0 = 0x1;
  constexpr static auto BUFFER_1 = 0x2;
  constexpr static auto INVALID_BUFFER = 0xFF;
  constexpr static auto LENGTH_BYTE_IDX = 0;
  constexpr static auto MODE_BYTE_IDX = 1;

  CANBackend(
    CANDriver& driver,
    BaudRate baudRate,
    tcb::span<CANEcu> ecus,
    tcb::span<CANParameter<Vehicle>> properties
  );

  auto connect(Vehicle& vehicle) -> bool override;
  auto isConnected() const -> bool override;
  auto update(Vehicle& vehicle) -> void override;
  auto logInformation() const -> void;

private:
  static auto log(int buffer, const ResponseMessage& message) -> void;
  auto nextParameter() -> CANParameter<Vehicle>&;
  auto ecuGate(u16 canId) -> CANEcu&;
  auto requestPID(CANParameter<Vehicle>& parameter) -> bool;
  auto resetProperties() const -> void;

  CANEcu mDefaultEcu{0x7DF};
  tcb::span<CANEcu> mEcus;
  tcb::span<CANParameter<Vehicle>> mParameters;
  CANDriver* mDriver;
  BaudRate mBaudRate;
  int mNextParameter{};
  bool mConnected{};
};

template <typename Vehicle>
CANBackend<Vehicle>::CANBackend(CANDriver& driver, BaudRate baudRate, tcb::span<CANEcu> ecus, tcb::span<CANParameter<Vehicle>> properties) :
  mEcus(ecus), mParameters(properties), mDriver(&driver), mBaudRate{baudRate}
{
}

template <typename Vehicle>
auto CANBackend<Vehicle>::connect(Vehicle& vehicle) -> bool {
  if (mDriver->isConnected()) {
    return true;
  }

  if (!mDriver->connect(mBaudRate)) {
    return false;
  }

  vehicle.setConnected(true);
  resetProperties();
  INFO("CAN Module Initialized");
  return true;
}

template <typename Vehicle>
auto CANBackend<Vehicle>::isConnected() const -> bool {
  return mDriver->isConnected();
}

template <typename Vehicle>
auto CANBackend<Vehicle>::nextParameter() -> CANParameter<Vehicle>& {
  auto& parameter = mParameters[mNextParameter++];
  if (mNextParameter >= mParameters.size()) {
    mNextParameter = 0;
  }
  return parameter;
}

template <typename Vehicle>
auto CANBackend<Vehicle>::ecuGate(u16 canId) -> CANEcu& {
  for (auto& gate : mEcus) {
    if (gate.canId == canId) {
      return gate;
    }
  }
  return mDefaultEcu;
}

template <typename Vehicle>
auto CANBackend<Vehicle>::update(Vehicle& vehicle) -> void {
  if (!mDriver->isConnected()) {
    ERROR("Not Connected");
    return;
  }

  if (!mDriver->checkConnectionIsStillActive()) {
    ERROR("Connection Lost");
    return;
  }

  auto now = Clock::Now();
  if (auto& parameter = nextParameter(); now.timeSince(parameter.metrics.lastRequestedAt) > parameter.frequency) {
    if (auto& ecu = ecuGate(parameter.message.canId); ecu.isAvailable(now)) {
      if (requestPID(parameter)) {
        parameter.messageSent(now);
        ecu.messageSent(now);
      }
    }
  }

  auto response = ResponseMessage{};
  while (mDriver->receive(response)) {
    auto mode = response.data[1];
    u16 pId;
    if (mode == 0x41) {
      pId = response.data[2];
    } else if (mode == 0x62) {
      pId = static_cast<u16>(response.data[2] << 8) | response.data[3];
    } else {
      // INFO("Unknown Mode");
      // log(buffer, response);
      continue;
    }

    for (auto& parameter : mParameters) {
      if (parameter.handles(response, pId)) {
        parameter.responseReceived(response, Clock::Now(), vehicle);
        ecuGate(parameter.message.canId).messageReceived();
        break;
      }
    }
  }
}

template <typename Vehicle>
auto CANBackend<Vehicle>::requestPID(CANParameter<Vehicle>& parameter) -> bool {
  auto& [canId, pId, mode] = parameter.message;
  DataBuffer data = {};

  auto canIdToUse = canId;
  if (mode == 1) {
    canIdToUse = 0x7DF;
    data[LENGTH_BYTE_IDX] = 0x02;
    data[MODE_BYTE_IDX] = mode;
    data[2] = static_cast<u8>(pId);
  } else {
    data[LENGTH_BYTE_IDX] = 0x03;
    data[MODE_BYTE_IDX] = mode;
    data[2] = static_cast<u8>(pId >> 8);
    data[3] = static_cast<u8>(pId & 0xFF);
  }

  if (!mDriver->send(canIdToUse, parameter.priority, data)) {
    ++parameter.metrics.sendFailures;
    ERROR("Failed to Send Request for PID: %X", parameter.message.pId);
    return false;
  }

  return true;
}

template <typename Vehicle>
auto CANBackend<Vehicle>::log(int buffer, const ResponseMessage& message) -> void {
  if (message.dlc == 0) {
    INFO("EMPTY MESSAGE from ID: %X", message.canId);
    return;
  }
  Serial.print("Buffer: ");
  Serial.print(buffer);
  Serial.print("  ID: 0x");
  if (!message.extended) {
    Serial.print(static_cast<uint16_t>(message.canId & 0xFFFF), HEX);
  } else {
    Serial.print(static_cast<uint16_t>(((message.canId >> 8) >> 8) & 0xFFFF), HEX);
    Serial.print(static_cast<uint16_t>(message.canId & 0xFFFF), HEX);
  }

  Serial.print("\tFrame: ");
  if (!message.extended) {
    Serial.print("Standard");
  } else {
    Serial.print("Extended");
  }

  if (!message.rtr) {
    Serial.print("\tDLC: ");
    Serial.print(message.dlc, DEC);

    Serial.print("\tData:");

    for (size_t i = 0; i < message.dlc; i++) {
      Serial.print(" 0x");
      Serial.print(message.data[i], HEX);
    }
    Serial.println();
  } else {
    Serial.println("\tRemote Transmission Request");
  }
}

template <typename Vehicle>
auto CANBackend<Vehicle>::resetProperties() const -> void {
  auto now = Clock::Now();
  auto offset = Duration::Zero();
  for (auto& parameter : mParameters) {
    auto initialTime = now - parameter.frequency + offset;
    parameter.reset(initialTime);
    offset += Duration::Milliseconds(1);
  }

  for (auto& gate : mEcus) {
    gate.reset();
  }
}

template <typename Vehicle>
auto CANBackend<Vehicle>::logInformation() const -> void {
  auto now = Clock::Now();

  Serial.printf(
    "%6s | %6s | %10s | %14s | %8s | %8s | %9s | %8s | %10s\n",
    "CAN ID", "PID", "Freq (ms)", "Avg Resp (ms)", "Sent", "Dropped", "Success %", "Failures", "Lag (ms)"
  );
  Serial.println("---------------------------------------------------------------------------------------------------------------------");
  for (const auto& parameter : mParameters) {
    auto successRate = parameter.metrics.sentMessages == 0
      ? 0.f
      : (100.f / parameter.metrics.sentMessages) * (parameter.metrics.sentMessages - parameter.metrics.droppedMessages);

    auto lag = now.timeSince(parameter.metrics.lastReceivedAt);
    if (lag <= parameter.frequency) {
      lag = Duration::Zero();
    }

    Serial.printf(
      "%6X | %6X | %10llu | %14llu | %8u | %8u | %8.1f%% | %8u | %10llu\n",
      parameter.message.canId,
      parameter.message.pId,
      parameter.frequency.asMilliseconds(),
      parameter.metrics.averageResponseTime.asMilliseconds(),
      parameter.metrics.sentMessages,
      parameter.metrics.droppedMessages,
      successRate,
      parameter.metrics.sendFailures,
      lag.asMilliseconds()
    );
  }
}

}

#endif
#endif //RGBLIB_CANMODULE_H
