# Bluetooth Presentation Timer | Pico 2 W

When a student is giving a presentation, we use three lights to help them keep track of time. A green light means they're good to keep talking. When it turns yellow, they have just 10 seconds left. When it turns red, their time is up.

To start again, tap **Reset**, then **Start**. To switch between the 30-second class demo and the 3-minute practice timer, flash the firmware for the time limit you want.

<img src="docs/prototype.jpg" alt="Pico 2 W on a breadboard with three LEDs, individual series resistors and a reset button" width="340">

*Our Pico 2 W prototype with the USB port at the bottom of the photo.*

## Parts

- Raspberry Pi Pico 2 W with headers
- Breadboard and jumper wires
- Micro-USB data cable
- Three LEDs (green, yellow and red) and three 220-ohm resistors, one for each LED
- One normally open momentary pushbutton
- A phone running MicroBlue
- A computer to upload the firmware and view the USB serial output

## Upload and operate on Windows

### 1. Upload the firmware

1. Click **Code → Download ZIP** and extract the files on your computer.
2. With the Pico disconnected from any external circuits, hold down **BOOTSEL** while plugging it into your computer with the Micro-USB data cable. Release **BOOTSEL** once it's connected.
3. Open File Explorer and look for the **RP2350** drive.
4. Copy **one** of the following files to the drive. For the class demonstration, use the first file.

| Use | Firmware | Time limit |
| --- | --- | --- |
| Class demo | [demo_30s.uf2](firmware/demo_30s.uf2) | 30 seconds |
| Practice | [practice_180s.uf2](firmware/practice_180s.uf2) | 3 minutes |

Copying the file replaces the existing program. The drive should disappear as the Pico restarts. For normal use, plug it in without holding **BOOTSEL**.

If **RP2350** doesn't appear, try a different data cable and USB port. Open Device Manager and see if a new device appears when you reconnect the Pico. If Windows can't detect it at all, check the USB connection before changing Bluetooth settings or trying picotool.

### 2. Check the serial monitor

In VS Code, open **Serial Monitor**, select the Pico's USB serial COM port and set the baud rate to **115200**. With the demo firmware, you should see `IDLE | 30 s` every two seconds. The 30 seconds are the time available for your presentation. The countdown hasn't started yet.

Send `s` to start or `r` to reset. You can check the serial connection before wiring the LEDs. The program doesn't use the onboard LED.

### 3. Set up MicroBlue

Give MicroBlue permission to use Bluetooth, then scan for `PicoTimer_Mohammed` and connect. Add two momentary buttons. Set the label and ID separately. The `b` is lowercase, followed by the number zero or one.

| Button label | ID | Alternate ID |
| --- | --- | --- |
| Start | `b0` | `start` |
| Reset | `b1` | `reset` |

Each button sends `1` when you press it and `0` when you release it. Tap **Reset**, then **Start**. Look for `BLE RX` and `RUNNING` in the serial monitor.

- If you receive data but the timer doesn't respond, check the button IDs and save the `BLE RX (hex)` line for troubleshooting.
- If the Pico doesn't appear in the app, check the Bluetooth status in the serial monitor, your phone's permissions and whether another device is already connected. The message `advertising requested` only tells you that the software asked the radio to start advertising.

## Wiring

**Unplug the USB cable before wiring.** The photo shows the USB port at the bottom. To follow the standard pin numbering, rotate the board so the USB port is at the top and the components still face up. Pins 1 through 20 run down the left side. Pins 21 through 40 run up the right side.

Connect **GND (physical pin 23)** to the common ground rail. Each LED needs its own resistor.

| Part | GPIO | Physical pin | Connection |
| --- | --- | --- | --- |
| Green LED | GP16 | 21 | GP16 → 220-ohm resistor → long leg. Short leg → GND. |
| Yellow LED | GP17 | 22 | GP17 → 220-ohm resistor → long leg. Short leg → GND. |
| Red LED | GP18 | 24 | GP18 → 220-ohm resistor → long leg. Short leg → GND. |
| Reset button | GP15 | 20 | Connect the switch between GP15 and GND. The code enables the internal pull-up. |

Use two switch contacts that connect only when you press the button. Keep the button away from the `RUN` and 5 V pins.

Plug the Pico back in normally and reconnect MicroBlue. In `IDLE`, all three lights are off. If your phone disconnects during a presentation, the countdown keeps going. You can still reset it with the button on the breadboard.

## Build from source

If you're using one of the firmware files above, you can skip this section.

### VS Code

Open the project folder containing `CMakeLists.txt`. Use the Raspberry Pi Pico extension to import the existing CMake project for `pico2_w`. Select your installed SDK and Arm toolchain, then click **Compile Project**.

This project's VS Code settings default to SDK 2.3.1. The included firmware was built with SDK 2.2.0, Arm GNU 13.3.Rel1 and picotool 2.2.0. You don't need Arduino libraries or any additional files from Week 13.

### Command line

Install Git, Python 3, CMake, Ninja, the Arm GNU toolchain and picotool. From a folder outside this project, download the [Pico SDK](https://github.com/raspberrypi/pico-sdk/tree/2.2.0) with its submodules, including lwIP, BTstack, TinyUSB and cyw43-driver.

```bash
git clone --branch 2.2.0 --recurse-submodules https://github.com/raspberrypi/pico-sdk.git
```

Set `PICO_SDK_PATH` to the root of the downloaded SDK. From the project folder, run the following commands.

```bash
cmake -S . -B build -G Ninja -DPICO_BOARD=pico2_w -DTIME_LIMIT=30
cmake --build build
```

For practice, use `-DTIME_LIMIT=180` in the first command and run both commands again. During the build, CMake generates `microblue_profile.h` from `microblue_profile.gatt`.

Copy `build/presentation_timer.uf2` to the **RP2350** drive using the BOOTSEL steps above.

### Optional upload with picotool

To try our professor's automatic upload method, close the serial monitor, connect just one Pico and run this command in PowerShell from the project folder.

```powershell
& "$HOME\.pico-sdk\picotool\2.3.0\picotool\picotool.exe" load -f -v -x .\build\presentation_timer.uf2
```

To upload the prebuilt demo, replace the last argument with `.\firmware\demo_30s.uf2`. Adjust the path to picotool if you have a different version installed. Automatic reboot requires compatible firmware on the Pico. If it doesn't work, use BOOTSEL.

## Design and testing

[main.cpp](main.cpp) checks USB, Bluetooth and the physical reset button on GP15. Each `Led` object controls one light. The `Button` class waits for the input to stay steady for 30 milliseconds so one press doesn't register multiple times. The `Countdown` class in [timer.hpp](timer.hpp) tracks elapsed time in milliseconds.

[radio.cpp](radio.cpp) is based on the CET 2411 Week 13 Bluetooth Commander starter and uses the same Bluetooth service and characteristic IDs. The parser follows the [MicroBlue message format](https://github.com/snappyxo/microblue-arduino). It also accepts plain `START` and `RESET` commands over Bluetooth. The Bluetooth controls don't require a password, so we use this setup for classroom demonstrations.

We used `btstack_config.h` from the Raspberry Pi `pico-examples` Bluetooth configuration and `pico_sdk_import.cmake` from the Pico SDK. See the [example license](EXAMPLES_LICENSE.txt) and [other included licenses](licenses).

### Software tests

To run the tests on your computer, open the project folder and use a desktop C++ compiler.

```bash
g++ -std=c++17 tests/check.cpp -o check
./check
```

The tests cover the 10-second warning, countdown completion, repeated Start commands, reset, button debounce and message decoding.

## Prototype results

We tried the 30-second demo on the Pico 2 W. The serial monitor showed `DONE | 0 s` at the end of the countdown and `IDLE | 30 s` after we tapped **Reset** in MicroBlue.

| Test | What we observed |
| --- | --- |
| Tap Start in MicroBlue | The green light came on and the countdown began. |
| Watch for the warning | The green light went out and the yellow light came on. The program makes this switch with 10 seconds left. |
| Wait for the countdown to finish | The red light came on after yellow and stayed on until we reset the timer. |
| Try both reset buttons | We tried Reset on the phone and the button on the breadboard separately. Both turned off the LEDs, and we could start the timer again. |

We watched the lights change without timing them with a separate stopwatch. We also built the 3-minute version and tested it in software only.
