# ☠️ VORTEX_360

Welcome to the VORTEX_360! This is a private Command & Control toolkit engineered for authorized hardware security research and payload automation.

### 📁 Repository Structure
Please read the setup requirements below. To explore the source code for all tools, open the **`vortex_360`** folder above.

---

### 🛠️ Hardware Requirements (CRITICAL)
This project is architecturally designed *only* for the **ESP32-C3** microcontroller. 
* **Supported Board:** ESP32-C3 (Super Mini / DevKit)
* **Warning:** The payloads utilize specific Bluetooth LE and Wi-Fi Coexistence protocols. Do not attempt to flash this on older ESP8266 or standard ESP32 boards as it will cause system crashes.

### 📦 Software & App Setup
To compile and upload the code using your PC or the **ArduinoDroid App** on mobile, you need:
1. **Board Manager:** Install "ESP32 by Espressif Systems". You MUST use **Version 2.0.17** for BLE stability.
2. **Library:** Download and include the `ESP32-BLE-Keyboard` library (via .zip manager).

---

### 🚀 VORTEX Tool Modules

*   **`VORTEX_WIFI_TOOL`**
    Extracts and manages targeted wireless network profiles and credentials.
    Generate 50+ fake signal.
    Capture hidden details of wifi.
*   **`VORTEX_URL_ROUTER_TOOL`**
    Generate fake wifi signal administrative URLs as a phishing tool.
*   **`VORTEX_CLIPBORD_TOOL`**
    Silently monitors and exfiltrates copied text/data from the target machine's clipboard.
*   **`VORTEX_BLUETOOTH_TOOL`**
    Establishes stealthy HID (Human Interface Device) connections without triggering system alerts.
    Genrate 50+ fake signal.
    Capture hidden details of bluetooth.
*   **`VORTEX_AUTO_KEYBOARD_TOOL`**
    Automates high-speed keystroke injection for seamless and rapid payload execution.
    work as a offensive tool and capture all information from target pc in just 10 seconds.