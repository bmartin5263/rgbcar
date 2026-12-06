//
// Created by Brandon on 10/4/26.
//

#ifndef RGBCAR_ELMPROPERTY_H
#define RGBCAR_ELMPROPERTY_H

#include <Util.h>

#include "OBD.h"
#include "PID.h"
#include "Types.h"
#include "Vehicle.h"

namespace rgb::car {

class Vehicle;

template <typename Vehicle>
using VehicleSetter = std::function<void(i32, Vehicle&)>;

template <typename Vehicle = VehicleImpl>
struct ELMParameter {
  PID pid{};
  VehicleSetter<Vehicle> vehicleSetter{};

  static auto Rpm() -> ELMParameter;
  static auto Speed() -> ELMParameter;
  static auto CoolantTemperature() -> ELMParameter;
  static auto FuelLevel() -> ELMParameter;
  static auto ThrottlePosition() -> ELMParameter;
};


template <typename Vehicle>
auto ELMParameter<Vehicle>::Rpm() -> ELMParameter {
  return ELMParameter{
    .pid = PID::RPM,
    .vehicleSetter = [](auto result, auto& vehicle) {
      vehicle.setRpm(result);
    }
  };
}

template <typename Vehicle>
auto ELMParameter<Vehicle>::Speed() -> ELMParameter {
  return ELMParameter{
    .pid = PID::SPEED,
    .vehicleSetter = [](auto result, auto& vehicle) {
      vehicle.setSpeed(result);
    }
  };
}

template <typename Vehicle>
auto ELMParameter<Vehicle>::CoolantTemperature() -> ELMParameter {
  return ELMParameter{
    .pid = PID::COOLANT_TEMP,
    .vehicleSetter = [](auto result, auto& vehicle) {
      vehicle.setCoolantTemp(static_cast<celsius>(result));
    }
  };
}

template <typename Vehicle>
auto ELMParameter<Vehicle>::FuelLevel() -> ELMParameter {
  return ELMParameter{
    .pid = PID::FUEL_LEVEL,
    .vehicleSetter = [](auto result, auto& vehicle) {
      vehicle.setFuelLevel(static_cast<float>(result) / 100.f);
    }
  };
}

template <typename Vehicle>
auto ELMParameter<Vehicle>::ThrottlePosition() -> ELMParameter {
  return ELMParameter{
    .pid = PID::THROTTLE,
    .vehicleSetter = [](auto result, auto& vehicle) {
      vehicle.setThrottlePosition(static_cast<float>(result) / 100.f);
    }
  };
}

}

#endif //RGBCAR_ELMPROPERTY_H
