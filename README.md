# Pika-PCU (Power Control Unit)

Wake-on-Lan (WoL) module using cheap ESP-01 microcontroller to control power of AMD/ASRock BC-250 remotely. The module accepts specified WoL packets and controls the power of the computer by simulating a button press on the motherboard. Not specifically designed for ASRock BC-250, but it should work with any motherboard that has a power button header.

## Motivation

This project is part of my custom BC-250 game console.
The case is available in [Printables]("https://www.printables.com/model/1714988-amd-bc-250-industrial-style-case-v10-without-stock")

This project took a lot of trial and error to develop.
If you’d like to support future improvements or buy me a coffee, I’d really appreciate it — but no pressure at all.

I’m just happy people are enjoying hack a day!

## Features

- Hooks up specified WoL packets to power on/off the computer
- Simulates a button press on and long press on the motherboard to control power
- Simple WEB interface for configuration and control

![webui](img/webui.jpg)

## Hardware

- See underlying schematic pdf for details, but the main components are:
  - ESP-01 microcontroller
  - 3pin DC-DC regulator module (e.g. AMS1117) to step down 12V to 3.3V for the ESP-01. You can find in [Amazon](https://www.amazon.com/dp/B089MZM12H?ref=ppx_yo2ov_dt_b_fed_asin_title) or AliExpress easily.
  - 2pcs photocouplers (e.g. PC817) to interface with the motherboard's power button header safely without risking damage to the motherboard or the microcontroller.

- Schematic: [pika-pcu-sch.pdf](doc/pika-pcu-sch.pdf)

![pcb layout](img/pcb_layout.jpg)

![pcb application](img/pcb_apply.jpg)

## Installation for BC-250

Hook up the PS_ON pin of the motherboard to the input of the photocoupler. For BC-250, the available pin is available on the back of power button (See photo)

For PS_ON status detection, you can use pin 9 of TPMS1 which comes out 3.3V when the system is powered on. Connect it to the input of the second photocoupler. 

![wiring](img/wiring1.jpg)
![wiring](img/wiring2.jpg)


## Initial Setup

When you first power on the ESP-01, it will create a Wi-Fi access point named "ESP_SETUP". Connect to this network using the default password "esp01pass".

Also you can set your AP credentials in the `main.cpp` file before flashing the firmware. Look for the following lines and replace with your Wi-Fi SSID and password:

```cpp
// Default Wi-Fi credentials (used when no saved config exists).
const char* WIFI_SSID = "your_wifi_ssid";
const char* WIFI_PASSWORD = "your_wifi_password";
```
