# esp32_OTA_test

ESP32 sketch that connects to WiFi and checks for over-the-air (OTA) firmware updates.

## WiFi credentials

The credentials are kept out of the repository. Before building, create a local `secrets.h`:

```bash
cp secrets.example.h secrets.h
```

Then edit `secrets.h` and set `WIFI_SSID` and `WIFI_PASS` to your network's values.
`secrets.h` is listed in `.gitignore`, so it will not be committed.
