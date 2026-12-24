//
// Created by Brandon on 9/20/26.
//

#ifndef RGBCAR_OBDBACKEND_H
#define RGBCAR_OBDBACKEND_H

#if !RGB_NATIVE

#include <span.hpp>
#include <Pin.h>
#include <Clock.h>
#include <Assertions.h>

#include "ELMParameter.h"
#include "OBD.h"
#include "VehicleBackend.h"

namespace rgb::car {

template <typename Vehicle = Vehicle>
class ELMBackend : public VehicleBackend<Vehicle> {
public:
  static constexpr auto DISCONNECT_TIMEOUT = Duration::Milliseconds(100);
  static constexpr auto READ_TIMEOUT_MS = 25;

  ELMBackend(Pin rx, Pin tx, tcb::span<ELMParameter<Vehicle>> properties)
    : mProperties(properties), mRx(rx), mTx(tx), mConnected(false) {
  }

  auto connect(Vehicle& vehicle) -> bool override;
  auto isConnected() const -> bool override;
  auto update(Vehicle& vehicle) -> void override;
  auto disconnect(Vehicle& vehicle) -> void;

private:
  COBD mObd{};
  tcb::span<ELMParameter<Vehicle>> mProperties;
  Timestamp mLastResponse{};
  Timestamp mLastUpdate{};
  Pin mRx;
  Pin mTx;
  bool mConnected;

  auto readPID(PID pid, Vehicle& vehicle, const VehicleSetter<Vehicle>& vehicleSetter) -> bool;
};


template <typename Vehicle>
auto ELMBackend<Vehicle>::connect(Vehicle& vehicle) -> bool {
  if (mObd.getState() == OBD_CONNECTED) {
    INFO("Vehicle already connected");
    mConnected = true;
    return true;
  }

  TRACE("Connecting");

  mConnected = false;

  auto rx = mRx.to<i8>();
  auto tx = mTx.to<i8>();

  if (!mObd.begin(rx, tx)) {
    ERROR("ELMBackend begin() failed with Pins RX=%i, TX=%i", rx, tx);
    return false;
  }

  if (!mObd.init()) {
    ERROR("ELMBackend init() failed with Pins RX=%i, TX=%i", rx, tx);
    return false;
  }

  INFO("ELMBackend ready");
  mConnected = true;
  vehicle.setConnected(true);
  mLastResponse = Clock::Now();

  return true;
}

template <typename Vehicle>
auto ELMBackend<Vehicle>::isConnected() const -> bool {
  return mConnected;
}

template <typename Vehicle>
auto ELMBackend<Vehicle>::update(Vehicle& vehicle) -> void {
  if (!mConnected) {
    return;
  }

  for (auto& [pid, vehicleSetter] : mProperties) {
    if (!readPID(pid, vehicle, vehicleSetter)) {
      if (Clock::Now().timeSince(mLastResponse) >= DISCONNECT_TIMEOUT) {
        disconnect(vehicle);
        return;
      }
    }
  }
}

template <typename Vehicle>
auto ELMBackend<Vehicle>::disconnect(Vehicle& vehicle) -> void {
  mObd = {};
  mConnected = false;
  vehicle.setConnected(false);
  INFO("ELMBackend Disconnected");
}

template <typename Vehicle>
auto ELMBackend<Vehicle>::readPID(PID pid, Vehicle& vehicle, const VehicleSetter<Vehicle>& vehicleSetter) -> bool {
  ASSERT(mObd.getState() == OBD_CONNECTED, "OBD not connected");

  if (int value; mObd.readPID(static_cast<byte>(pid), value, READ_TIMEOUT_MS)) {
    mLastResponse = Clock::Now();
    vehicleSetter(value, vehicle);
    return true;
  }
  return false;
}

}

#endif //RGBCAR_OBDBACKEND_H
#endif