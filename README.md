# AirAdv 0.1 experimental prototype

Upload all files including .github/workflows/build.yml to GitHub. In Actions select Build AirAdv and Run workflow. Download AirAdv-firmware after a successful build. Extract the ZIP. The binary is an application image, not a merged flash image. Confirm your M5Launcher version accepts app-only images and the ADV board configuration before installation. Back up existing firmware/data first. Do not flash if incompatible.

Keys: 1 Wi-Fi, 2 BLE, 3 hybrid; S start/stop; B business, M message, U HTTPS URL; Enter saves, Del erases; Q QR. Settings are stored in NVS, not SD. Wi-Fi is an open, local-only network with no internet; connect voluntarily and visit http://192.168.4.1 if captive portal does not appear. QR uses configured HTTPS URL or local portal (requires Wi-Fi connection). BLE is a nonconnectable standard service UUID beacon, not a notification sender. No receiver app, NFC hardware, web push or LoRa integration yet. Test only with consenting users. No personal data collection.

Uncompiled and untested source: board settings, library compatibility, coexistence and launcher image format require validation. No guarantee of successful build or installation. If compilation fails, share the Actions log.
