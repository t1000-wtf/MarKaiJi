🐱 PersianPet
A tiny virtual companion. A whole lot of personality.
<p align="center">
  <img src="PersianPet/assets/persianpet.webp" alt="PersianPet running on the M5StickC Plus 2" width="650">
</p><p align="center">
  <strong>Bring a little Persian cat to life in the palm of your hand!</strong>
</p><p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32-blue" alt="ESP32">
  <img src="https://img.shields.io/badge/Device-M5StickC%20Plus%202-orange" alt="M5StickC Plus 2">
  <img src="https://img.shields.io/badge/Language-C%2B%2B-blue" alt="C++">
  <img src="https://img.shields.io/badge/Framework-Arduino-00979D" alt="Arduino">
  <img src="https://img.shields.io/badge/Build-PlatformIO-orange" alt="PlatformIO">
</p>✨ Meet PersianPet
PersianPet is a tiny virtual companion inspired by classic virtual pets like Tamagotchi. It brings an animated pixel-art Persian cat to the M5StickC Plus 2, turning a small embedded device into a pocket-sized companion.

PersianPet is designed to feel alive: it can blink, look around, react to button presses and movement, stretch, fall, recover, and eventually fall asleep when left alone.

Small device. Big personality.
🎮 Features
Feature	Description
🐾 Animated companion	Pixel-art cat sprites and animated expressions.
🎭 Personality	Spontaneous behaviors give the pet a sense of character.
👀 Expressions	Blinking, looking around, curious reactions, and shaking.
💤 Sleep behavior	The pet rests after a period of inactivity.
🤸 Animations	Stretching, falling, and recovery sequences.
🔄 Motion detection	Uses the device's built-in IMU to react to movement.
🔋 Battery indicator	Displays the device's battery percentage.
💡 Brightness control	Screen brightness adjustment.
🎮 Button interactions	Physical buttons trigger different reactions.
🧰 Hardware
- M5StickC Plus 2
- USB-C cable
- Computer for development and firmware upload
💻 Development environment
- C++
- Arduino Framework
- ESP32
- PlatformIO
- M5Unified
- M5GFX
Requirements
1. Visual Studio Code
2. PlatformIO IDE extension
3. USB drivers, if required by your operating system.
🚀 Getting started
This repository contains the PersianPet project inside the PersianPet/ directory.
1. Clone the repository
git clone https://github.com/t1000-wtf/MarKaiJi.git
cd MarKaiJi/PersianPet
2. Open the project
Open the PersianPet folder in Visual Studio Code and make sure PlatformIO is installed.
3. Build the firmware
pio run -e m5stickc-plus2
4. Upload to the device
Connect your M5StickC Plus 2 using USB-C, then run:
pio run -e m5stickc-plus2 -t upload
After the upload completes, PersianPet should start on the device.
🎨 Make it yours
PersianPet is a project for learning, experimentation, and creativity. You can explore the code and create your own non-commercial modifications.

Ideas to try:
- Draw and add new pixel-art sprites.
- Create new animations and expressions.
- Add behaviors and personality traits.
- Customize the interface.
- Experiment with new interactions.
If you share your modifications, please respect the project's license.
📁 Project structure
The main firmware project is located in PersianPet/:
PersianPet/
├── assets/
├── include/
├── src/
├── test/
├── platformio.ini
└── README.md
The exact contents may evolve as the project develops.
📜 License
PersianPet is distributed under the PolyForm Noncommercial License 1.0.0.

You may use, study, modify, and share the project for non-commercial purposes, subject to the license terms. Commercial use is not permitted.

See the [LICENSE.md](LICENSE.md) file in the repository for the complete license terms.
<p align="center">
  Made with ❤️, C++, and a little pixel-art cat.
  <br>
  <strong>PersianPet — Your pocket-sized Persian companion. 🐱</strong>
</p>
