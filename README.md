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

⚠️ Caution & Compatibility Notes

• Experimental / Hardware-Specific: This firmware was built and tested specifically on a TENSTAR / LilyGO T-Display (ESP32-D0WD) paired with a specific Flipper Zero firmware version. It may not work out of the box on other ESP32 boards, Flipper Zero firmware forks, or newer/older Flipper BLE protocol revisions.
• Hardcoded MAC Address: You must replace flipperAddress in the sketch with your own Flipper Zero's Bluetooth MAC address before flashing.
• Single BLE Slot Limit: The Flipper Zero only supports one active BLE connection at a time. Make sure the official Flipper Mobile App is disconnected on your phone before powering on the T-Display.
• First-Time Pairing: Initial pairing requires entering the Flipper Zero's 6-digit passkey via the Arduino Serial Monitor (115200 baud). If pairing fails after firmware updates, clear saved Bluetooth devices on the Flipper Zero and erase/re-bond the ESP32.
• Use at Your Own Risk: Provided as-is for educational and personal hobbyist use.
