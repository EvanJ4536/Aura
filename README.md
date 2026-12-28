# Aura
Aura is an ESP8266-based wireless experimentation platform featuring 802.11 beacon frame manipulation, and a lightweight web interface for controlled wireless security research.
It hosts its own access point and provides a simple web interface for managing custom SSIDs and controlling beacon transmission without having to reflash the device.

![home](images/aura_home.png)

## Features

- Built-in web interface
- Custom SSID management
- Randomized MAC addresses
- Beacon transmission controls
- Serial debugging and resource monitoring

## Hardware

- ESP8266

## Usage

1. Upload `Aura.ino` to an ESP8266 using the Arduino IDE.
2. Connect to the device's Wi-Fi network.
3. Navigate to `192.168.1.1` in your browser.
4. Use the web interface to manage custom SSIDs.

![home_with_ssids](images/aura_home_with_ssids.png)
![wifi_list](images/wifi_list_1.png)

## Disclaimer

Aura was developed for educational purposes and wireless experimentation. It is intended for use only in controlled, authorized testing environments.
Do not use this project to disrupt, interfere with, or impersonate third-party wireless networks. Users are responsible for complying with applicable laws and regulations, including FCC regulations in the United States.
