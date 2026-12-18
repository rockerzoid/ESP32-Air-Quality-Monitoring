# ESP32 air quality monitor

An ESP32 samples an MQ-135 gas sensor and a temperature and humidity sensor every 2.5 seconds. It hosts a dashboard over its own Wi-Fi network, so a nearby phone or laptop can display readings without an internet connection.

![Dashboard showing three sensor graphs, buzzer controls and a threshold of 3500](images/dashboard.webp)

## How the alert works

The MQ-135 reading is a **raw 12-bit ADC value** from 0 to 4095. In the photo, the reading is 3138. With the default threshold of 3500, the buzzer stays off in automatic mode. At 3500 or above, it sounds. The dashboard also lets you change the threshold, override the buzzer and export samples as CSV.

This prototype shows relative changes. It does not measure calibrated AQI or gas concentrations in ppm. A reading below the threshold does not establish that the air is safe.

## Firmware and hardware

| Signal | ESP32 GPIO | Purpose |
|---|---|---|
| MQ-135 analog signal | 34 | Raw sensor reading |
| DHT data | 4 | Temperature and humidity |
| Buzzer control | 26 | 2 kHz alert |

These are software pin assignments, not a complete wiring guide. Verify the sensor output voltage is compatible with the ESP32 before connecting it.

<img src="images/prototype.jpeg" width="320" alt="Breadboard prototype with ESP32, sensors, relay and fan">

The photo shows experimental hardware including a relay and fan. This sketch controls the buzzer only. It serves HTML, CSS and JavaScript directly from the ESP32 and does not require Flask or drive an OLED.

## Run the dashboard

1. Install ESP32 board support in Arduino IDE, the Adafruit DHT sensor library and Adafruit Unified Sensor.
2. Open [AirMonitor.ino](AirMonitor/AirMonitor.ino). Check the actual sensor label. The sketch selects DHT22. If your module is a DHT11, change the DHTTYPE definition to DHT11.
3. In the AirMonitor folder, copy secrets.example.h to secrets.h. Inside the quotes in the copy, enter a unique private password of 8–63 ASCII characters. Keep secrets.h off GitHub. The sketch intentionally stops compilation without this file.
4. Select the matching ESP32 board and port. Upload and open Serial Monitor at 115200 baud. Restart the board to see the dashboard IP.
5. Connect to AirQuality_ESP32 using your password. Open the printed IP with http:// in a browser. Anyone on this network can change the controls, so keep access private.
6. Check that the graphs update. To test the display without generating fumes, compare the current reading with a higher threshold, then a lower one in automatic mode. Restore 3500 afterwards.

## Inside the code

The main loop reads sensors and calls updateBuzzer(). The browser requests JSON from /data and draws the graphs. The /control and /threshold routes handle user changes. Restarting the board restores the default threshold.
