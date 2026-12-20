//
// Created by Brandon on 10/11/25.
//

#ifndef RGBCAR_CANAPPLICATION_H
#define RGBCAR_CANAPPLICATION_H

#include <Clock.h>
#include <Log.h>

#include "CANBackend.h"
#include "Every.h"
#include "MCP2515Driver.h"
#include "TwaiDriver.h"
#include "VehicleApplication.h"

using namespace rgb;
using namespace rgb::car;

enum class GearPosition {
  P, R, N, D, L
};
struct GearPositionChanged : BaseEvent {};
struct GearNumberChanged : BaseEvent {};
struct BrakePressed : BaseEvent {};
struct BrakeReleased : BaseEvent {};

using CANAppEvents = VehicleEvent<
  GearPositionChanged,
  GearNumberChanged,
  BrakePressed,
  BrakeReleased
>;
using CANApp = VehicleApplication<CANAppEvents>;

class MyVehicle : public VehicleImpl {
public:
  auto gearNumber() const -> u8 { return mGearNumber; }
  auto gearPosition() const -> GearPosition { return mGearPosition; }
  auto isBrakeApplied() const -> bool { return mBrakeApplied; }
  auto isOverdriveActive() const -> bool { return mOverdriveActive; }
  auto isTCSActive() const -> bool { return mTCSActive; }
  auto isInfoButtonPressed() const -> bool { return mInfoButtonPressed; }
  auto isSelectButtonPressed() const -> bool { return mSelectButtonPressed; }
  auto areParkingLightsActive() const -> bool { return mParkingLightsActive; }

  auto setGearNumber(u8 value) -> void {
    if (auto prev = mGearNumber.exchange(value); prev != value) {
      CANApp::PublishEvent(GearNumberChanged{{ Clock::Now() }});
    }
  }

  auto setGearPosition(GearPosition value) -> void {
    if (auto prev = mGearPosition.exchange(value); prev != value) {
      INFO("Gear Position Changed");
      CANApp::PublishEvent(GearPositionChanged{{ Clock::Now() }});
    }
  }

  auto setBrakeApplied(bool value) -> void {
    if (auto prev = mBrakeApplied.exchange(value); prev != value) {
      if (value) {
        INFO("Brake Pressed");
        CANApp::PublishEvent(BrakePressed{{ Clock::Now() }});
      }
      else {
        INFO("Brake Released");
        CANApp::PublishEvent(BrakeReleased{{ Clock::Now() }});
      }
    }
  }

private:
  atomic<u8> mGearNumber{};
  atomic<GearPosition> mGearPosition{};
  atomic<bool> mBrakeApplied{};
  atomic<bool> mOverdriveActive{true};
  atomic<bool> mTCSActive{true};
  atomic<bool> mInfoButtonPressed{};
  atomic<bool> mSelectButtonPressed{};
  atomic<bool> mParkingLightsActive{};
};

class CANApplication : public VehicleApplication<VehicleEvents, MyVehicle> {
protected:
  auto configureVehicleApp(Configurer& app) -> VehicleTaskMode override {
    return VehicleTaskMode::AUTO_ADD_VEHICLE_TASK;
  }

#if !RGB_NATIVE
  auto vehicleBackend() -> VehicleBackend<MyVehicle>& override {
    static auto ecus = std::array {
      CANEcu{0x7DF}, CANEcu{0x760}, CANEcu{0x720}
    };
    static auto parameters = std::array{
      CANParameter<MyVehicle>::Rpm(),
      CANParameter<MyVehicle>::Speed(),
      CANParameter<MyVehicle>::CoolantTemperature(),
      CANParameter<MyVehicle>::FuelLevel(),
      CANParameter<MyVehicle>::ThrottlePosition(),
      CANParameter<MyVehicle>{
        .message = CANRequestMessage::UnifiedDiagnostic(0x7DF, 0x11B3),
        .dataMapper = [](const DataBuffer& buffer) {
          return buffer[4];
        },
        .vehicleSetter = [](auto result, auto& vehicle) {
          switch (result) {
            case 0x2:
              vehicle.setGearNumber(1);
              break;
            case 0x4:
              vehicle.setGearNumber(2);
              break;
            case 0x6:
              vehicle.setGearNumber(3);
              break;
            case 0x8:
              vehicle.setGearNumber(4);
              break;
            default:
              ERROR("No Gear Number Mapping For: %x", result);
          }
        },
        .frequency = Duration::Milliseconds(50),
        .priority = 2
      },
      CANParameter<MyVehicle>{
        .message = CANRequestMessage::UnifiedDiagnostic(0x7DF, 0x11B6),
        .dataMapper = [](const DataBuffer& buffer) {
          return buffer[4];
        },
        .vehicleSetter = [](auto result, auto& vehicle) {
          switch (result) {
            case 0x8C:
              vehicle.setGearPosition(GearPosition::P);
              break;
            case 0x78:
              vehicle.setGearPosition(GearPosition::R);
              break;
            case 0x64:
              vehicle.setGearPosition(GearPosition::N);
              break;
            case 0x58:
            case 0x56:
              vehicle.setGearPosition(GearPosition::D);
              break;
            case 0x2C:
            case 0x2A:
              vehicle.setGearPosition(GearPosition::L);
              break;
            default:
              ERROR("No Gear Position Mapping For: %x", result);
          }
        },
        .frequency = Duration::Milliseconds(50),
        .priority = 2
      },
      CANParameter<MyVehicle>{
        .message = CANRequestMessage::UnifiedDiagnostic(0x7DF, 0xA211),
        .dataMapper = [](const DataBuffer& buffer) {
          return buffer[5];
        },
        .vehicleSetter = [](auto result, auto& vehicle) {
          switch (result) {
            case 0x8:
              vehicle.setBrakeApplied(false);
              break;
            case 0xA:
              vehicle.setBrakeApplied(true);
              break;
            default:
              ERROR("No Brake Pressure Applied Mapping For: %x", result);
          }
        },
        .frequency = Duration::Milliseconds(50),
        .priority = 2
      },
    };
    // static auto driver = MCP2515Driver{PinNumber{D11}, ClockRate::MHZ_8};
    static auto driver = TwaiDriver{PinNumber{D11}, PinNumber{D12}};
    static auto backend = CANBackend<MyVehicle>{driver, BaudRate::BAUD_500, ecus, parameters};
    return backend;
  }
#endif

  auto update() -> void override {
    if (static auto lastLoggedDataAt = Timestamp{}; Every(Duration::Seconds(1), lastLoggedDataAt)) {
#if !RGB_NATIVE
      static_cast<CANBackend<MyVehicle>&>(vehicleBackend()).logInformation();
#endif
      vehicle().logInformation();
    }
  }
};


#endif //RGBCAR_CANAPPLICATION_H
