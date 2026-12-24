//
// Created by Brandon on 8/12/26.
//

#ifndef RGBCAR_VEHICLEAPPLICATION_H
#define RGBCAR_VEHICLEAPPLICATION_H

#include "IVehicleApplication.h"
#include <UserApplication.h>

#include "CANBackend.h"
#include "VehicleEvents.h"
#include "VehicleBackend.h"
#include "Vehicle.h"

#if RGB_NATIVE
#include "MockBackend.h"
#include "VehicleControlPanel.h"
#endif

#ifndef RGB_VEHICLE_CORE_PRIORITY
#define RGB_VEHICLE_CORE_PRIORITY 1
#endif

#ifndef RGB_VEHICLE_CORE_STACK_SIZE
#define RGB_VEHICLE_CORE_STACK_SIZE 8192
#endif


namespace rgb::car {

enum class VehicleTaskMode {
  AUTO_ADD_VEHICLE_TASK,
  MANUALLY_ADDING_VEHICLE_TASK
};

template<typename EventVariantT = VehicleEvents, typename VehicleT = Vehicle>
class VehicleApplication : public UserApplication<EventVariantT>, public IVehicleApplication {

public:
  // ReSharper disable once CppRedundantTypenameKeyword - typename is actually required
  using AnyEvent = typename UserApplication<EventVariantT>::AnyEvent;
  // ReSharper disable once CppRedundantTypenameKeyword - typename is actually required
  using Configurer = typename UserApplication<EventVariantT>::Configurer;

  auto publishVehicleEvent(const VehicleEvents& vehicleEvent) -> void override;

protected:
  using UserApplication<EventVariantT>::mEventMap;

#if RGB_NATIVE
  VehicleControlPanel controlPanel;
#endif

  virtual auto configureVehicleApp(Configurer& app) -> VehicleTaskMode = 0;
  virtual auto vehicle() -> VehicleT& {
    static auto instance = VehicleT{};
    return instance;
  }

  auto start() -> void override;

#if RGB_NATIVE
  virtual auto vehicleBackend() -> VehicleBackend<VehicleT>& {
    static auto backend = MockBackend<VehicleT>{};
    return backend;
  }

  // Ticks the vehicle control panel. Subclasses overriding update()
  // must call VehicleApplication::update() themselves to keep it running.
  auto update() -> void override;
#else
  virtual auto vehicleBackend() -> VehicleBackend<VehicleT>& = 0;
#endif

private:
  auto configure(Configurer& app) -> void final {
    instance = this;

    const auto vehicleTaskMode = configureVehicleApp(app);
#if RGB_NATIVE
    // app.addBackgroundTask([this] {
    //   controlPanel.update(vehicle());
    // });
#else
    if (vehicleTaskMode == VehicleTaskMode::AUTO_ADD_VEHICLE_TASK) {
      app.addBackgroundTask([this] {
        auto& backend = vehicleBackend();
        auto& car = vehicle();
        if (!backend.isConnected()) {
          backend.connect(car);
        }
        else {
          backend.update(car);
        }
      });
    }
#endif
  }

};

template<typename EventVariantT, typename VehicleT>
auto VehicleApplication<EventVariantT, VehicleT>::publishVehicleEvent(const VehicleEvents& vehicleEvent) -> void {
  auto event = std::visit([](auto&& e) {
    return AnyEvent{e};
  }, vehicleEvent);
  auto uid = vehicleEvent.index();
  if (auto it = mEventMap.find(uid); it != mEventMap.end()) {
    for (auto& handler : it->second) {
      handler(event);
    }
  }
}

template<typename EventVariantT, typename VehicleT>
void VehicleApplication<EventVariantT, VehicleT>::start() {
  UserApplication<EventVariantT>::start();
  Debug::SetBlinker(BlinkerColor::GREEN, [this] {
    return vehicle().isConnected();
  });
}

#if RGB_NATIVE
template<typename EventVariantT, typename VehicleT>
auto VehicleApplication<EventVariantT, VehicleT>::update() -> void {
  controlPanel.update(vehicle());
}
#endif


}

#endif //RGBCAR_VEHICLEAPPLICATION_H
