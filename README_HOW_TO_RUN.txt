CITY FLIGHT 3D — SUPER SIMPLE RUN GUIDE
=======================================

OPTION 1: INSTANT PLAY ON WINDOWS (NO GITHUB, NO INSTALLS!)
1. Right-click the ZIP file -> "Extract All...".
2. Double-click "1_DOUBLE_CLICK_TO_PLAY.bat".
   - Opens in a clean standalone game window (just like an .exe).
   - ESP32 Bluetooth ("Connect BLE") and USB ("Connect USB") work immediately!
3. Click "Connect BLE", select "ESP32_Flight_Controller", and click "TAKE OFF".

ESP32 WIRING (MPU-6050 -> ESP32):
- VCC -> 3.3V
- GND -> GND
- SDA -> GPIO 21 (D21)
- SCL -> GPIO 22 (D22)
Flash "ESP32_Flight_Controller.ino" to your ESP32 and keep it flat for 1 second on power-up.

OPTION 2: IF YOU STILL WANT A SINGLE .EXE FILE
Upload all the extracted files to a new GitHub repo -> click the "Actions" tab ->
wait ~4 minutes -> download "CityFlight3D-EXE" from Artifacts!
