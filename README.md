# 🐱 PersianPet

### A tiny virtual companion. A whole lot of personality.

\<p align="center">
&#x20; \<img src="assets/persianpet.jpg" alt="PersianPet running on M5StickC Plus 2" width="500">
\</p>

\<p align="center">
&#x20; \<strong>Bring a little Persian cat to life in the palm of your hand!\</strong>
\</p>

\<p align="center">
&#x20; \<img src="[https://img.shields.io/badge/Platform-ESP32-blue](https://img.shields.io/badge/Platform-ESP32-blue)" alt="ESP32">
&#x20; \<img src="[https://img.shields.io/badge/Device-M5StickC%20Plus%202-orange](https://img.shields.io/badge/Device-M5StickC%20Plus%202-orange)" alt="M5StickC Plus 2">
&#x20; \<img src="[https://img.shields.io/badge/Language-C%2B%2B-blue](https://img.shields.io/badge/Language-C%2B%2B-blue)" alt="C++">
&#x20; \<img src="[https://img.shields.io/badge/Framework-Arduino-00979D](https://img.shields.io/badge/Framework-Arduino-00979D)" alt="Arduino">
&#x20; \<img src="[https://img.shields.io/badge/License-PolyForm%20Noncommercial-purple](https://img.shields.io/badge/License-PolyForm%20Noncommercial-purple)" alt="PolyForm Noncommercial">
\</p>

---

## ✨ Meet your new virtual pet

PersianPet is a virtual pet inspired by the classic **Tamagotchi**, featuring an adorable pixel-art Persian cat designed to live inside the M5StickC Plus 2.

More than just a character on a screen, PersianPet has its own personality, spontaneous behaviors, animations, and reactions to your interactions.

Watch it blink, look around, stretch, sleep, react to movement, and express itself through charming pixel-art animations.

**Small device. Big personality. Endless possibilities.**

## 🎮 Features

| Feature                | Description                                                   |
| ---------------------- | ------------------------------------------------------------- |
| 🐾 Animated pet        | Multiple pixel-art animations and expressions.                |
| 🎭 Personality         | Spontaneous behaviors that make every interaction feel alive. |
| 👀 Expressions         | Blinking, looking around, shaking, and curious reactions.     |
| 💤 Sleep mode          | Your pet rests after periods of inactivity.                   |
| 🤸 Animations          | Stretching, falling, and recovery animations.                 |
| 🔄 Motion detection    | Uses the built-in IMU to detect movement and orientation.     |
| 🔋 Battery indicator   | Displays the device's real battery percentage.                |
| 💡 Brightness control  | Adjustable screen brightness.                                 |
| 🎮 Button interactions | Physical buttons trigger different pet reactions.             |

## 📸 Gallery

\<p align="center">   \<img src="assets/persianpet.jpg" width="75%" alt="PersianPet device"> \</p>

\<p align="center">   \<em>More photos and animation previews coming soon!\</em> \</p>

## 🛠️ Hardware requirements

To build your own PersianPet, you will need:

- **M5StickC Plus 2** — the main device.
- USB-C cable — for programming and power.
- Computer with Visual Studio Code.
- A little curiosity and creativity!

## 💻 Software requirements

Install the following tools before starting:

1. [Visual Studio Code](https://code.visualstudio.com/)
2. [PlatformIO IDE](https://platformio.org/install/ide?install=vscode)
3. USB drivers, if required by your computer.

The project uses:

- C++
- Arduino Framework
- ESP32
- M5Unified
- M5GFX
- PlatformIO

## 🚀 Getting started

### 1. Clone the repository

```bash
git clone https://github.com/t1000-wtf/PersianPet.git
```

Enter the project directory:

```bash
cd PersianPet
```

### 2. Open the project

Open the cloned folder in Visual Studio Code.

Make sure the PlatformIO extension is installed and configured.

### 3. Build the firmware

Open the PlatformIO terminal and execute:

```bash
pio run -e m5stickc-plus2
```

This compiles the firmware for the M5StickC Plus 2.

### 4. Connect your device

Connect your M5StickC Plus 2 to your computer using a USB-C cable.

Make sure the device is detected and the correct serial port is available.

### 5. Upload the firmware

Run:

```bash
pio run -e m5stickc-plus2 -t upload
```

Wait for the upload to finish.

### 6. Enjoy your PersianPet!

Your virtual Persian cat is ready to come to life!

## 🎨 Make it yours!

One of the main goals of PersianPet is to encourage creativity and experimentation.

You can explore the source code, customize the pet, and create your own version.

Some ideas:

- Create new cat animations.
- Add different expressions and behaviors.
- Experiment with new personalities.
- Customize the interface.
- Improve the interaction system.
- Add your own pixel-art sprites.

Feel free to experiment and share your non-commercial modifications with the community, respecting the project license.

## 🧩 Project structure

```text
PersianPet/
│
├── src/
│   ├── main.cpp
│   ├── cat_renderer.cpp
│   ├── cat_state_machine.cpp
│   ├── cat_personality.cpp
│   └── cat_input.cpp
│
├── include/
│   ├── cat_types.h
│   ├── cat_sprites_fixed.h
│   └── cat_state_machine.h
│
├── platformio.ini
├── LICENSE
└── README.md
```

*The structure above illustrates the main project modules. Check the repository for the current file organization.*

## 💙 Community & Contributions

PersianPet is a project made for fun, learning, and creativity.

Have an idea for a new animation or behavior? Feel free to explore, customize, and share your non-commercial improvements.

Let's make this little virtual cat even more expressive!

## 📜 License

This project is licensed under the **PolyForm Noncommercial License 1.0.0**.

You are allowed to use, study, modify, and share the project for non-commercial purposes, subject to the license terms.

**Commercial use is not permitted.**

See the [LICENSE](LICENSE) file for the complete terms.

---

\<p align="center">
&#x20; Made with ❤️, C++, and a little pixel-art cat.
&#x20; \<br>
&#x20; \<strong>PersianPet — Your pocket-sized Persian companion. 🐱\</strong>
\</p>
