# Waveshare ESP32-S3-Touch-LCD-2.8C port

This checkout is configured for the **ESP32-S3-Touch-LCD-2.8C**, rather than
the 1.85B named in the upstream README.

## What changed

- Display: 480x480 RGB565 ST7701S on the RGB peripheral, with a 12 MHz pixel
  clock and a PSRAM framebuffer.
- Display setup: GPIO1/GPIO2 carry the ST7701S 3-wire command channel. The
  PCA9554 at I2C address `0x20` controls LCD reset, touch reset and LCD CS.
- Touch: GT911 at the address selected by its reset sequence, on GPIO15/GPIO7
  I2C with its interrupt on GPIO16.
- Backlight: GPIO6 PWM.
- UI canvas: 480x480. The original 360x360 artwork is retained and centred;
  the dashboard itself remains usable, with extra space around its rim.

## Deliberate first-port limits

The upstream firmware assumes the 1.85B's BQ27220 battery gauge, ES8311 audio
codec and four-bit SDMMC wiring. Those devices do not exist on the 2.8C.

- The old audio driver is disabled so it cannot steal RGB display pins. Alerts
  still appear on screen.
- Battery-gauge readings can be unavailable until they are converted to the
  2.8C's GPIO4 ADC measurement.
- microSD ride logging is not enabled yet. The 2.8C card socket is SPI and
  needs an SDSPI implementation with its chip select on PCA9554 pin 3.

## Build

Use ESP-IDF 5.5 or newer. From the project root:

```powershell
idf.py fullclean
idf.py reconfigure
idf.py build
idf.py -p COMx flash monitor
```

The first `reconfigure` downloads the GT911 component declared in the board
manifest. Replace `COMx` with the programming port of the board.

If the panel stays black, keep the serial monitor open. The relevant boot
messages begin with `PCA9554`, `ST7701 command pins`, `RGB panel` and `GT911`.
