# flights-m4

A display for nearby flights using the Adafruit MatrixPortal M4.

It periodically scans for flights within a certain radius of a point, and
displays information about them.

*Project status: there are some visual bugs displaying flights whose data is
incomplete, but things work well enough that the display can be left unattended
for long periods of time.*

Note: this project is using an unofficial FlightRadar24 API which is subject to
break at any time. It's for entertainment purposes only.

![Image of an LED matrix displaying a flight from Denver to Oakland](sample.jpg)

## Hardware

- 64x32 RGB LED Matrix - 4mm pitch: https://www.adafruit.com/product/2278
- Adafruit Matrix Portal - CircuitPython Powered Internet Display: https://www.adafruit.com/product/4745

## Build

Use [PlatformIO](https://platformio.org/) to build the project.

### Secrets

Before building, you will need to create a `config_secret.h` file in the `src/`
directory. This will contain some currently-hardcoded sensitive data, such as
your WiFi credentials and scan location. (Note that it will be unencrypted in
the firmware.)

You can copy `config_secret.h.example` to `config_secret.h` and fill in the
defines using the same format as the example.
