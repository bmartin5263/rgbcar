# rgbcar
[![PlatformIO Registry](https://badges.registry.platformio.org/packages/bdon/library/rgbcar.svg)](https://registry.platformio.org/libraries/bdon/rgbcar)

Vehicle-based extension to [rgblib](https://github.com/bmartin5263/rgblib) adding vehicle connectivity. See it in action on [Instagram](https://rgbcar.io)

Features:
- Vehicle reading pinned to ESP32's second core to prevent interfering with LED effects rendering
- ELM327 and CAN backends that canbe customized based on which PIDs you are interested in
- Mock vehicle interface for local testing

## Example

```c++
#include <array>

#include "LEDStrip.h"
#include "VehicleApplication.h"
#if !RGB_NATIVE
#include "MCP2515Driver.h"
#endif

using namespace rgb;
using namespace rgb::car;

inline auto ledStrip = LEDStrip<12, D2_RGB>{};

class ExampleApplication : public VehicleApplication<> {
protected:
  auto configureVehicleApp(Configurer& app) -> VehicleTaskMode override {
    app.addPixels(ledStrip);
    return VehicleTaskMode::AUTO_ADD_VEHICLE_TASK;
  }

#if !RGB_NATIVE
  auto vehicleBackend() -> VehicleBackend<>& override {
    static auto ecus = std::array {
      CANEcu{0x7E0}
    };
    static auto parameters = std::array {
      CANParameter<>::Rpm()
    };
    static auto driver = MCP2515Driver{PinNumber{A0}, ClockRate::MHZ_8};
    static auto backend = CANBackend<>{driver, BaudRate::BAUD_500, ecus, parameters};
    return backend;
  }
#endif

  auto postDraw() -> void override {
    ledStrip.fill(Color::GREEN().lerpClamp(Color::RED(), vehicle.rpm() / 5000.f));
  }
};

auto app = ExampleApplication{};

auto setup() -> void {
  app.setup();
}

auto loop() -> void {
  app.loop();
}
```

`configureVehicleApp` returns a `VehicleTaskMode`, which controls who runs the backend:

- `AUTO_ADD_VEHICLE_TASK` - `VehicleApplication` adds a background task that connects and updates the backend
- `MANUALLY_ADDING_VEHICLE_TASK` - no task is added, so your application is responsible for adding one

`RGB_NATIVE` builds ignore this value and always run the vehicle control panel.

## Vehicle Template

`VehicleApplication<>` takes in as its 2nd parameter the `Vehicle` implementation that the backend writes its results to.
This is defaulted to `VehicleImpl`, which uses atomics for its parameters.
If a parameter you want is not defined here, you can replace it with another class that provides the methods you need.

## Vehicle Backend

The framework features two user-selectable backends that handle requesting information from the vehicle.
The choice of backend affects how you connect the controller to the car and how information is requested.

- `ELMBackend` - uses serial communication with an ELM-compatible adapter, for example [this one](https://freematics.com/store/index.php?route=product/product&product_id=83)
- `CANBackend` - uses CAN communication with an adapter that exposes CAN bus line, for example [this one](https://www.amazon.com/iKKEGOL-Connector-Universal-Pigtail-Motorcycle/dp/B09QYFB7N8/ref=sr_1_5)

These are "selected" by overriding `auto vehicleBackend() -> VehicleBackend<>&` in `VehicleApplication`.
If `RGB_NATIVE` is enabled, this is not needed since a `MockBackend` will automatically be used.

Like `VehicleApplication<>`, `VehicleBackend<>` is also templated by the Vehicle implementation which defaults to `VehicleImpl`.
The parameters of the backend are templated as well. Those will be omitted below for readability.

### ELMBackend

The `ELMBackend` constructor takes the following parameters:

| Parameter            | Usage                                      |
|----------------------|--------------------------------------------|
| `PinNumber rx`       | Controller RX pin                          |
| `PinNumber tx`       | Controller TX pin                          |
| `span<ELMParameter>` | Configuration of what paramters to monitor |

The `ELMParameter` constructor takes the following parameters:

| Parameter                                | Usage                                                  |
|------------------------------------------|--------------------------------------------------------|
| `PID pid`                                | OBD-II Mode 1 SAE J1979 PID                            |
| `VehicleSetter<Vehicle> vehicleSetter{}` | Function that sets the result to the vehicle interface |

### CANBackend

The `CANBackend` constructor takes the following parameters:

| Parameter             | Usage                                      |
|-----------------------|--------------------------------------------|
| `CANDriver& driver`   | Driver for the CAN hardware                |
| `BaudRate baudRate`   | CAN Bus BAUD Rate                          |
| `span<CANEcu> ecus`   | ECU ids to monitor                         |
| `span<CANParameter>`  | Configuration of what paramters to monitor |

Two drivers are provided:

- `MCP2515Driver{PinNumber csPin, ClockRate clockRate}` - an MCP2515 connected over SPI
- `TwaiDriver{PinNumber txPin, PinNumber rxPin}` - the ESP32's built-in TWAI controller with a CAN transceiver

The `CANParameter` constructor takes the following parameters:

| Parameter                                     | Usage                                                               |
|-----------------------------------------------|---------------------------------------------------------------------|
| `CANRequestMessage message`                   | The CAN Message template for the request                            |
| `Function<i32(const DataBuffer&)> dataMapper` | Function that converts the data buffer's result into a 32 bit value |
| `VehicleSetter<Vehicle> vehicleSetter{}`      | Function that sets the result to the vehicle interface              |
| `Duration frequency`                          | How often to query for this paramter                                |
| `u8 priority`                                 | Send priority                                                       |

The `CANRequestMessage` constructor takes the following parameters:

| Parameter                                | Usage                 |
|------------------------------------------|-----------------------|
| `u16 canId`                              | The CAN Message id    |
| `u16 pId`                                | Parameter id to query |
| `u8 mode`                                | Mode to query         |

## Instrumentation

If an SD card is detected, the Vehicle process will log vehicle data at a configurable interval to a log file on the SD card

The format is in binary, use `vlog-to-csv.py` to convert it to CSV for analysis

See Also
- `class VehicleLogger`
- `struct VehicleData`