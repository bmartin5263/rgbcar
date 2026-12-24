# Bugs

## Vehicle connect/disconnect events are not published

- `CANBackend` never calls `setConnected(false)`, so `isConnected()` on the vehicle stays true after the connection is lost.

## `configureVehicleApp`'s `VehicleTaskMode` is ignored in native builds

- `RGB_NATIVE` builds add the control panel background task whichever value is returned.
