# EcoClap

EcoClap is a smart lamp prototype that I built with an ESP32. It can be controlled by clapping, but it refuses to turn on during daylight, so no energy is wasted when natural light is enough. When it gets dark, the lamp turns on by itself, and when daylight returns, it turns off again. Every action the lamp takes is reported over Wi-Fi to a live web dashboard, together with the reason behind it.

## About the Project

The main idea of EcoClap is to combine three things: the hands-free control of a clap switch, the daylight awareness of a street lamp, and the monitoring of an IoT device. Ordinary clap switches react to any sound at any time of day, and ordinary light-sensing lamps cannot be controlled by the user. EcoClap brings both together around one simple rule: the lamp only works when it is actually needed.

The lamp follows these rules:

- When the room is bright, the lamp stays off, even if someone claps.
- When the room gets dark, the lamp turns on automatically.
- At night, a single clap turns the lamp on and a double clap turns it off.
- Three or more claps are not recognised, and the lamp state does not change.
- When daylight returns, the lamp turns off automatically.

## What I Built

I started by designing and testing the control logic in a Wokwi simulation, where a pushbutton was used instead of claps. After the logic worked, I moved to real hardware.

I wired the circuit on a breadboard with an ESP32 DevKit board, a sound sensor module, an LDR light sensor, a 5 V relay module and LEDs as the lamp. The LDR is connected as a voltage divider with a 10 kΩ resistor to GPIO 34, the sound sensor's output goes to GPIO 27, and the relay is controlled from GPIO 26. The sensors run on 3.3 V, while the relay and the lamp LEDs run on 5 V from the board's VIN pin.

I wrote the firmware in C++ using the Arduino IDE and uploaded it to the ESP32. Then I tested and calibrated the system on the real hardware: I adjusted the sound sensor's sensitivity so that background noise is not counted as a clap, tuned the timing so that single and double claps are told apart reliably, and set the light thresholds based on real sensor readings.

## The Wi-Fi Dashboard

The ESP32 connects to Wi-Fi and runs its own small web server, so the dashboard can be opened from any phone or computer on the same network without installing anything. The page updates every second and shows:

- whether the lamp is on or off, and whether the system is in day or night mode
- the current light level from the LDR
- how many minutes the lamp has been on
- how many claps were blocked during daytime
- an estimate of the energy saved compared to a lamp that is always on
- the last ten notifications with their time, explaining why the lamp turned on, turned off, or did not turn on

<p align="center">
  <img src="dashboard.png" alt="EcoClap dashboard" width="360">
</p>

For example, if someone claps while the room is bright, the dashboard shows: *"Daytime mode: the lamp stays off to save energy."*

## How It Works

The ESP32 reads the light sensor continuously and uses an average value so that a passing shadow does not change the mode. It uses two thresholds: below 1500 counts as night and above 2000 counts as day. The gap between them prevents the lamp from flickering at dusk.

For clap detection, each sharp sound peak is counted as one clap, and echoes within 150 ms are ignored. After the last clap, the system waits one second and then decides whether it was a single clap, a double clap, or an invalid pattern.

## A Problem I Solved

During testing, the relay stayed on no matter what the code did. The reason was that the relay module turns on with a LOW signal and needs almost 5 V to turn off, but an ESP32 pin can only give 3.3 V. I solved this without any extra parts by placing an LED in series on the relay's signal line. The LED adds a voltage drop, so the ESP32's 3.3 V output now turns the relay off, and a LOW signal turns it on.

## Running the Project

To run the project, install the Arduino IDE and the "esp32 by Espressif Systems" board package, select **ESP32 Dev Module** as the board, and enter your Wi-Fi name and password at the top of `EcoClap.ino`. The ESP32 only supports 2.4 GHz networks, so a phone hotspot is a good option. After uploading the code, open the Serial Monitor at 115200 baud; it shows the dashboard address, which can be opened in any browser on the same network.

## Future Improvements

In the future, the prototype could be placed in a proper enclosure, clap detection could be tested in noisier environments, and the data could be sent to an MQTT broker for long-term logging.

---

*Developed as a mini project for the CEN4100 – Internet of Things course.*
