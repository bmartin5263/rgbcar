//
// Created by Brandon on 10/11/25.
//

#ifndef RGBLIB_EXAMPLEAPPLICATION_H
#define RGBLIB_EXAMPLEAPPLICATION_H

#include "LEDMatrix.h"
#include "LEDStrip.h"
#include "VehicleApplication.h"
#include "MockBackend.h"

using namespace rgb;
using namespace rgb::car;

inline auto strip = LEDStrip<40, D5_RGB>();
inline auto grid = LEDMatrix<8, 8, D2_RGB, RgbwSupport::ENABLE>();
inline auto connected = false;

class RpmApplication : public VehicleApplication<> {
protected:
  auto configure(Configurer& app) -> void override {
    VehicleApplication::configure(app);
    grid.setBrightness(.2f);
    app.addPixels(grid);
    app.addPixels(strip);

    app.on<VehicleConnected>([](auto&) {
      connected = true;
    });
    app.on<VehicleDisconnected>([](auto&) {
      connected = false;
    });
  }

#if !RGB_NATIVE
  auto vehicleBackend() -> VehicleBackend<>& override {
    static auto ecus = std::array {
      CANEcu{0x7E0}
    };
    static auto parameters = std::array {
      CANParameter<>::Rpm()
    };
    static auto backend = CANBackend<>{PinNumber{A0}, ClockRate::MHZ_8, BaudRate::BAUD_500, ecus, parameters};
    return backend;
  }
#endif

  auto postDraw() -> void override {
    if (connected) {
      grid.fill(Color::GREEN().lerpClamp(Color::RED(), vehicle.rpm() / 9999.f));
      strip.fill(Color::GREEN().lerpClamp(Color::RED(), vehicle.rpm() / 9999.f));
    }
    else {
      grid.fill(Color::RED());
      strip.fill(Color::RED());
    }
  }
};


#endif //RGBLIB_EXAMPLEAPPLICATION_H
