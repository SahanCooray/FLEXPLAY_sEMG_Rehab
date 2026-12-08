# FLEXPLAY_sEMG_Rehab
# 🐶 Barnaby's Meadow Run — Dual-Channel sEMG 3D Rehab Adventure

An open-source, low-cost, gamified upper-limb neuro-rehabilitation system designed for children with **Cerebral Palsy (CP)** and motor impairments. Using two wearable surface electromyography (sEMG) sensors and an **ESP32-S3**, wrist flexion and extension movements are processed in real time and streamed directly into a browser-based 3D Three.js adventure—requiring **zero software installation** on the clinic laptop.

![Full System Setup](docs/images/banner-setup.jpg)
> *Replace `docs/images/banner-setup.jpg` with a photo of your ESP32-S3 sensor bands connected to a laptop running Barnaby's Meadow Run.*

---

## 🎯 Project Motivation & Open-Access Vision

Conventional repetitive physiotherapy exercises can feel tiring and monotonous for pediatric patients, leading to reduced engagement and compliance. **Barnaby's Meadow Run** transforms wrist flexion and extension training into a cheerful, reward-driven 3D game.

Built entirely from globally accessible, low-cost components and a single self-contained HTML5 file, this project is designed so therapists, researchers, caregivers, and makers anywhere in the world can replicate and deploy gamified motor rehabilitation at minimal cost.

---

## ✨ Key Features

### 🧠 Real-Time Embedded DSP (ESP32-S3)
* **Crosstalk-Free Dual-Channel Acquisition:** 16× hardware oversampling per channel with multiplexer flush reads to eliminate ADC bleed between Flexor and Extensor channels.
* **Strict 500 Hz Digital Filter Pipeline:**
  * **20 Hz High-Pass Biquad Filter:** Removes slow baseline drift and cable motion artifacts.
  * **50 Hz Notch Biquad Filter :** Suppresses AC mains powerline interference even under jumper-wire conditions.
  * **100 Hz Low-Pass Biquad Filter:** Eliminates high-frequency electronic hiss.
* **Full-Wave Rectification & Envelope Smoothing:** Converts raw bipolar muscle bursts into a smooth, responsive effort envelope (`alpha = 0.05`).
* **3-Stage Auto-Calibration + Manual Gate:** Automatically measures DC offset and resting noise floor on boot (or anytime via the onboard `BOOT` button / Web Serial `'c'` command), paired with a hard dead-zone gate.
* **Lag-Free 50 Hz Web Serial Streaming:** Decimates the 500 Hz internal DSP loop to 50 packets/sec over USB, maintaining an uninterrupted connection across unlimited rounds without reconnecting.

### 🩺 Clinical & Patient-Centered Controls
* **Left Hand & Right Hand Modes:** One-click switching automatically mirrors controls (**Left Hand:** Extension = Left, Flexion = Right | **Right Hand:** Flexion = Left, Extension = Right) along with gauges and sliders.
* **Guided 3-Step Patient Calibration Wizard:** Measures resting baseline (3 s), comfortable wrist extension (4 s), and comfortable wrist flexion (4 s). Uses the **70th–95th percentile** to reject stray motion spikes and sets individualized thresholds at **45% of comfortable effort**.
* **Co-Contraction Priority Handling:** When both agonist and antagonist muscles exceed thresholds simultaneously (common in spastic CP), priority is dynamically given to the higher-activated side so gameplay remains fluid.
* **Targeted Therapy Patterns:** Switch between **Alternating L/R**, **Extension Focus (70%)** (targeting weak wrist extensors), and **Adventure Mix**, plus **2-Lane** or **3-Lane (+Center Rest)** configurations.
* **Live Therapist Overrides & CSV Session Export:** Fine-tune thresholds, speed, and duration live mid-session, and export a timestamped `.csv` clinical log (catch rate, extension/flexion rep counts, best streak, and peak EMG values) at the end of every round.

### 🎮 Child-Friendly 3D Game & Sensory Feedback
* **Zero-Install Offline 3D Graphics:** Built with Three.js (`r128`) using procedural geometry and textures—runs directly in Chrome or Edge without an internet connection or local server.
* **3 Switchable Worlds:** *Sunny Meadow*, *Beach Boardwalk*, and *Candy Sunset*.
* **Clear Spatial Cues & Positive-Only Audio:** Glowing target lane guides, ground rings under floating treats for depth perception, live vertical power gauges, pentatonic musical chimes, golden star bonuses, and milestone rainbow arches—with no harsh failure buzzers.

---

## 🛠️ Hardware Bill of Materials (BOM)

| Component | Qty |
| :--- | :---: |
| **ESP32-S3 Development Board** | 1 |
| **Muscle BioAmp Candy** (or equivalent 3-electrode sEMG AFE) | 2 |
| **Dry Surface Electrodes & Snap Cables** | 6 |
| **Velcro Arm Bands / Straps** | 2 | 
| **USB Data Cable** | 1 | 

### 🔌 Wiring Pinout

| Sensor Channel | Target Muscle | BioAmp Pin | ESP32-S3 Pin |
| :--- | :--- | :---: | :---: |
| **Channel 1 (Flex)** | Flexor carpi radialis / palmaris longus | `OUT` | **GPIO 9** (`ADC1_CH8`) |
| **Channel 2 (Ext)** | Extensor digitorum / carpi radialis | `OUT` | **GPIO 10** (`ADC1_CH9`) |
| **Power (Both)** | — | `VCC` | **3.3V** *(Do NOT use 5V on ESP32 GPIO)* |
| **Ground (Both)** | — | `GND` | **GND** |

![Hardware Prototype](docs/images/hardware-prototype.jpg)
> *Replace `docs/images/hardware-prototype.jpg` with a close-up photo of your ESP32-S3 and dual BioAmp Candy sensor setup.*

---

## 🚀 Step-by-Step Setup Guide

### Step 1: Assemble Hardware & Place Electrodes
1. Wire both **Muscle BioAmp Candy** boards to `3.3V`, `GND`, `GPIO 9` (Flexor), and `GPIO 10` (Extensor) on the ESP32-S3.
2. Clean the forearm skin with an alcohol wipe for lower impedance.
3. Place **Sensor 1 (`IN+`, `IN-`)** along the inner forearm muscle belly (wrist flexors) and **Sensor 2 (`IN+`, `IN-`)** along the outer forearm muscle belly (wrist extensors).

### Step 2: Flash the ESP32-S3 Firmware
1. Open `firmware/esp32s3_dual_emg_dsp/esp32s3_dual_emg_dsp.ino` in the **Arduino IDE**.
2. Select your board under **Tools → Board → ESP32 Arduino → ESP32S3 Dev Module** and select the active **COM / ttyUSB** port.
3. Click **Upload**. Keep the patient's arm relaxed for ~2.5 seconds after boot while the board runs its 3-stage startup auto-calibration.
4. *(Important)* Close the Arduino Serial Monitor before opening the browser so the serial port is free.

### Step 3: Launch the Game in Browser
1. Open `web-app/RehabGame.html` in **Google Chrome** or **Microsoft Edge** (Web Serial API required).
2. Select **Left Hand** or **Right Hand** on the welcome screen.
3. Click **🔌 Connect ESP32-S3** and choose your ESP32 COM port from the browser popup.

### Step 4: Calibrate & Play!
1. Follow the on-screen **3-Step Calibration Wizard** .
2. Click **🎮 Start Adventure!** to begin.
3. Use the collapsible **Therapist Controls** drawer in the bottom-left corner to adjust thresholds, speed, lane mode, or world theme anytime. After each round, click **▶️ Play Again!** to start immediately without reconnecting USB, or **📊 Save CSV** to log session metrics.

---

## 📸 Screenshots & Gallery

| Patient Calibration Wizard | 3D Gameplay & Biofeedback HUD |
| :---: | :---: |
| ![Calibration Wizard](docs/images/calibration-wizard.png) | ![Gameplay Screenshot](docs/images/gameplay-meadow.png) |

---

## 📊 Logged Clinical Session Metrics (CSV Export)

Each exported CSV file records:
* `Timestamp`, `Hand_Side` (`LEFT` / `RIGHT`), `Duration_Sec`, `Lanes`, `Pattern`, `Speed`
* `Score`, `Treats_Caught`, `Treats_Spawned`, `Catch_Pct`, `Best_Streak`
* `Ext_Reps`, `Flex_Reps`, `Ext_Threshold`, `Flex_Threshold`, `Peak_Ext`, `Peak_Flex`

---

## ⚠️ Disclaimer & License

This hardware and software prototype is intended for **research, educational, and supervised rehabilitation training purposes**. Always ensure proper electrical isolation (battery-powered laptop or medical-grade isolated USB hub) when attaching surface electrodes to human participants.

Released under the **MIT License** , free to use, modify, and share for accessible rehabilitation worldwide.
