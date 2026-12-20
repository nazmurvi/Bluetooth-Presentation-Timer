# Bluetooth Presentation Timer | Pico 2 W

A silent cue for a student giving a talk. Green means keep speaking, yellow means 10 seconds remain, and red means time is up. Use Reset before starting again. Switching between 30 seconds and 3 minutes requires flashing the corresponding firmware.

<img src="docs/prototype.jpg" alt="Pico 2 W breadboard with three LEDs, series resistors and a reset button" width="330">

## Parts

- Raspberry Pi Pico 2 W with headers, breadboard, jumper wires and a Micro-USB data cable
- Green, yellow and red LEDs, each with a separate 220-ohm resistor
- One normally open momentary pushbutton
- Phone running MicroBlue and a computer for uploading and viewing USB serial output

## Upload and operate on Windows

1. Download the repository using **Code → Download ZIP** and extract it. Disconnect the Pico from external circuits. Hold BOOTSEL while plugging the board directly into your computer with a Micro-USB data cable. Release BOOTSEL when connected.
2. Look in File Explorer for RP2350. If missing, try another known data cable and USB port. Check Device Manager for a new device while reconnecting. If Windows sees nothing, a Bluetooth code change or picotool command cannot fix that connection.
3. Copy only firmware/demo_30s.uf2 to RP2350. This replaces the existing program. The drive should disappear when the board restarts. Do not hold BOOTSEL during normal use.
4. Open the new USB serial COM port in VS Code at 115200. Look for IDLE and 30 s every two seconds. Send a single s to start or r to reset. No external LED is needed for serial testing. The onboard LED is unused.
5. In MicroBlue, scan for PicoTimer_Mohammed and connect. Give the app Bluetooth permissions. Create two momentary buttons in order, Start with ID b0 and Reset with ID b1 (lowercase b, digit zero or one). Press sends 1 and release sends 0. The firmware also accepts IDs start and reset. A button label alone does not change its ID.
6. Tap Reset then Start. Check the serial log for BLE RX and RUNNING. If bytes arrive without a state change, record the hex line and button IDs. If no device appears, check the serial BLE status, phone permissions and whether a different client is connected. Advertising requested is a software status, not proof of a radio signal.

## Wiring

Unplug USB before wiring. The photo shows USB at the bottom. For standard pin numbering, turn the board component side up with USB at the top. Physical pins count down the left side from 1 to 20 and up the right from 21 to 40. Connect GND (physical pin 23) to a common ground rail.

| Part | GPIO | Physical pin | Connection |
| --- | --- | --- | --- |
| Green | GP16 | 21 | GPIO through 220 ohms to long LED leg, short leg to GND |
| Yellow | GP17 | 22 | Same, with its own resistor |
| Red | GP18 | 24 | Same, with its own resistor |
| Reset | GP15 | 20 | Momentary switch to GND, internal pull-up enabled |

Use opposite switch contacts that connect only while pressed. Do not connect the switch to RUN or 5 V. All lights are off in IDLE. If the phone disconnects, the countdown continues and the physical reset still works.

## Build from source

Open the project folder containing CMakeLists.txt in VS Code. Use the Raspberry Pi Pico extension to import the existing CMake project for pico2_w. Select your installed SDK and matching Arm toolchain. The VS Code defaults use SDK 2.3.1. The bundled binaries were built with SDK 2.2.0, Arm GNU 13.3.Rel1 and picotool 2.2.0. No Arduino libraries or missing Week 13 files are required.

For a command-line build, use a complete [Pico SDK checkout](https://github.com/raspberrypi/pico-sdk/tree/2.2.0) with submodules (including lwIP, BTstack, TinyUSB and cyw43-driver), set PICO_SDK_PATH to its root, and install Python 3, CMake, Ninja, Arm GNU and picotool. To obtain the SDK, run `git clone --branch 2.2.0 --recurse-submodules https://github.com/raspberrypi/pico-sdk.git` outside this repository. CMake generates microblue_profile.h from microblue_profile.gatt during compilation.

From this project folder run

    cmake -S . -B build -G Ninja -DPICO_BOARD=pico2_w -DTIME_LIMIT=30
    cmake --build build

Use -DTIME_LIMIT=180 instead for practice. Copy build/presentation_timer.uf2 as above. To try the professor's automatic upload method instead, close the serial monitor, connect just one Pico and run in PowerShell from this folder:

    & "$HOME\.pico-sdk\picotool\2.3.0\picotool\picotool.exe" load -f -v -x .\build\presentation_timer.uf2

For a prebuilt upload replace the final path with .\firmware\demo_30s.uf2. Adjust the tool path if your installed version differs. Automatic reboot requires compatible running firmware. If unavailable, use BOOTSEL.

## Design and testing

main.cpp polls USB, Bluetooth and GP15. Led drives each output. Button debounces for 30 ms. Countdown in timer.hpp uses elapsed milliseconds. radio.cpp adapts the supplied CET 2411 Week 13 Bluetooth Commander starter and its service UUIDs. The MicroBlue parser follows https://github.com/snappyxo/microblue-arduino and also accepts plain START and RESET over BLE. btstack_config.h comes from Raspberry Pi pico-examples bluetooth/config. pico_sdk_import.cmake comes from the Pico SDK. See included licenses. The BLE controls do not require authentication. Use for a local classroom demonstration.

Host checks from the project folder with a desktop C++ compiler:

    g++ -std=c++17 tests/check.cpp -o check
    ./check

## Prototype results

The 30-second demo was tested on the physical Pico 2 W. USB serial showed the countdown reaching DONE and returning to IDLE after a Bluetooth reset.

| Test | Observation |
| --- | --- |
| Tap Start in MicroBlue | The green LED turned on and the countdown started. |
| Watch for the warning | Yellow followed green. The program switches at 10 seconds remaining. |
| Wait for the countdown to finish | Red followed yellow and stayed on until reset. |
| Try both reset controls | Phone Reset and the breadboard button each cleared the LEDs. The timer could start again. |

The color sequence was observed without a separate stopwatch measurement. The 180-second version was compiled and tested in software only. The host tests check the warning threshold, completion, repeated Start commands, reset, button debounce and message decoding.
