# Bugs

## Vehicle connect/disconnect events are not published

- `VehicleImpl::setConnected` only stores the value, so `VehicleConnected` and `VehicleDisconnected` never fire.
  `examples/Rpm` still registers handlers for both.
- The previous approach, publishing from `setConnected`, had a race condition. A new solution is needed.
- `CANBackend` never calls `setConnected(false)`, so `isConnected()` on the vehicle stays true after the connection is lost.

## `configureVehicleApp`'s `VehicleTaskMode` is ignored in native builds

- `RGB_NATIVE` builds add the control panel background task whichever value is returned.
