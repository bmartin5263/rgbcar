//
// Created by Brandon on 9/20/26.
//

#include "Vehicle.h"

#include <Clock.h>
#include <Log.h>

#include "IVehicleApplication.h"

namespace rgb::car {

auto Vehicle::rpm() const -> revs_per_minute {
  return mRpm;
}

auto Vehicle::speed() const -> kph {
  return mSpeed;
}

auto Vehicle::coolantTemp() const -> celsius {
  return mCoolantTemp;
}

auto Vehicle::fuelLevel() const -> percent {
  return mFuelLevel;
}

auto Vehicle::throttlePosition() const -> percent {
  return mThrottlePosition;
}

auto Vehicle::isConnected() const -> bool {
  return mConnected;
}

auto Vehicle::logInformation() const -> void {
  static constexpr auto BoolToString = [](bool value) -> const char* { return value ? "true" : "false"; };

  log::printMessage("%-22s | %s", "Parameter", "Value");
  log::printMessage("-------------------------------------");
  log::printMessage("%-22s | %d rpm", "RPM", rpm());
  log::printMessage("%-22s | %d mph / %d kph", "Speed", ToMph(speed()), speed());
  log::printMessage("%-22s | %.1f F / %.1f C", "Coolant Temp", CToF(coolantTemp()), coolantTemp());
  log::printMessage("%-22s | %.1f%%", "Fuel Level", fuelLevel() * 100.f);
  log::printMessage("%-22s | %.1f%%", "Throttle Position", throttlePosition() * 100.f);
  log::printMessage("%-22s | %s", "Connected", BoolToString(isConnected()));
}

auto Vehicle::setRpm(revs_per_minute value) -> void {
  mRpm = value;
}

auto Vehicle::setSpeed(kph value) -> void {
  mSpeed = value;
}

auto Vehicle::setCoolantTemp(celsius value) -> void {
  mCoolantTemp = value;
}

auto Vehicle::setFuelLevel(percent value) -> void {
  mFuelLevel = value;
}

auto Vehicle::setThrottlePosition(percent value) -> void {
  mThrottlePosition = value;
}

auto Vehicle::setConnected(bool value) -> void {
  if (auto prev = mConnected.exchange(value); prev != value) {
    if (value) {
      IVehicleApplication::PublishVehicleEvent(VehicleConnected{});
    }
    else {
      IVehicleApplication::PublishVehicleEvent(VehicleDisconnected{});
    }
  }
}

}
