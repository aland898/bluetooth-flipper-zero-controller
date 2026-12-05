# bluetooth-flipper-zero-controller
Wireless BLE remote firmware for ESP32 T-Display to control a Flipper Zero via Protobuf RPC D-pad inputs—no receiver board needed. ⚠️ Experimental: tested on TENSTAR T-Display; requires setting your Flipper MAC address and may not work on all setups.MORE INFO IN README





Flipper Zero BLE Remote for LilyGO / TENSTAR T-Display (ESP32)

A lightweight, headless Bluetooth Low Energy (BLE) remote firmware for the ESP32 T-Display that connects directly to a Flipper Zero and sends Protobuf RPC D-pad input commands—no extra receiver board or GPIO wiring required.
Designed for controlling open .ir remotes or navigating menus wirelessly using the T-Display's two built-in buttons (GPIO 0 and GPIO 35).

Controls

• Left Button (GPIO 0):
	• Short Press: Up
	• Long Press (~0.6s): Down
	• Double Click: Back
• Right Button (GPIO 35):
	• Short Press: OK (Short)
	• Long Press (~0.6s): OK (Long)

Features

• Direct BLE RPC Connection: Pairs natively with the Flipper Zero's BLE Serial & RPC service (8fe5b3d5-2e7f-4a98-2a48-7acc60fe0000) and saves the bonding key in flash.
• Auto-Connect & Reconnect: Automatically connects on power-up and retries every 2 seconds if disconnected.
• Zero Screen Overhead: Screen stays off to keep latency minimal and extend battery life.

Requirements


1. Hardware

• Board: LilyGO TTGO T-Display or TENSTAR T-Display (ESP32-D0WD)
• Cable: USB-C data cable (charge-only cables will not detect a COM port)
• Target Device: Flipper Zero with Bluetooth enabled

2. USB-to-Serial Drivers

Depending on your T-Display revision/clone, install the matching driver if no COM port appears when plugged in:
• CH9102 / CH340 Driver (most TENSTAR & newer LilyGO T-Display boards)
• CP210x USB to UART Bridge VCP Driver (older LilyGO T-Display boards)

3. Software & Arduino Libraries

• Arduino IDE (v2.x recommended)
• Board Package: esp32 by Espressif Systems (via Boards Manager)
	• Board Selection: TTGO T1 or ESP32 Dev Module
	• Upload Speed: 115200 (recommended if clones fail to sync at 921600)
• Library: NimBLE-Arduino by h2zero (install via Arduino Library Manager)

Quick Setup & Pairing

1. Set Your Flipper MAC Address: Find your Flipper Zero's Bluetooth MAC address (via the Flipper Mobile App or a BLE scanner like nRF Connect) and replace flipperAddress at the top of the .ino file.
2. Disconnect Phone: Close the Flipper Mobile App on your phone so the Flipper's single BLE connection slot is free.
3. Flash the ESP32: Select your board and COM port in Arduino IDE and click Upload. (If esptool gets stuck on Connecting...., hold down the Left button (GPIO 0) on the T-Display until uploading begins.)
4. First-Time Pairing: Open the Serial Monitor at 115200 baud, press RST on the T-Display, and type the 6-digit pairing PIN displayed on your Flipper Zero screen when prompted. Once paired, the bond is saved for future wireless use.

⚠️ Caution & Compatibility Notes

• Experimental / Hardware-Specific: Built and tested specifically on a TENSTAR T-Display (ESP32-D0WD) with a specific Flipper Zero firmware build. It may not work out of the box on other ESP32 boards, Flipper Zero firmware forks, or different Flipper BLE protocol revisions.
• Pre-Compiled .bin Notice: If flashing a pre-compiled .bin from Releases, note that the target Flipper MAC address is hardcoded—you must compile from source with your own MAC address.
• Single BLE Slot Limit: The Flipper Zero only allows one active BLE connection at a time.
• Re-Pairing Issues: If pairing fails after a Flipper firmware update, go to Settings → Bluetooth → Forget All Devices on the Flipper Zero and erase/re-bond the ESP32.
• Use at Your Own Risk: Provided as-is for educational and personal hobbyist use.
