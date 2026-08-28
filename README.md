# Real-Time Smart Captioning Glasses

An ESP32-based assistive smart-glasses prototype designed to convert spoken
language into text and display the resulting captions on a compact OLED
display in real time.

The system combines embedded audio acquisition, wireless communication,
Python-based audio processing, and AI-powered speech recognition using
OpenAI Whisper.

---

## 📌 Project Overview

The Smart Captioning Glasses prototype captures surrounding speech using an
INMP441 digital microphone connected to an ESP32.

The ESP32:

1. Detects the presence of sound.
2. Captures audio through the I²S interface.
3. Buffers the captured audio.
4. Transmits the audio through the wireless communication system.
5. Receives transcribed text.
6. Displays the resulting text on an OLED display.

The speech-to-text processing is performed using a Python server running
OpenAI Whisper.

The project demonstrates the integration of:

- Embedded systems
- ESP32 firmware
- Digital audio acquisition
- I²S communication
- SPI display communication
- Wi-Fi networking
- MQTT messaging
- Python server development
- Audio processing
- AI-based speech recognition

---

## 🎯 Objective

The objective of this project is to develop a wearable system capable of
providing real-time captions from spoken language.

The prototype is intended to demonstrate how an embedded device can capture
real-world audio and work together with an AI-based speech recognition system
to provide readable text output.

---

## 🏗️ System Architecture

```text
                  ┌──────────────────┐
                  │   INMP441 Mic    │
                  │  Digital Audio   │
                  └────────┬─────────┘
                           │
                           │ I²S
                           ▼
                  ┌──────────────────┐
                  │      ESP32       │
                  │                  │
                  │ Sound Detection  │
                  │ Audio Capture    │
                  │ Audio Buffering  │
                  │ Wi-Fi            │
                  │ MQTT             │
                  └────────┬─────────┘
                           │
                           │ Wireless
                           ▼
                  ┌──────────────────┐
                  │ Python Server /  │
                  │ Audio Processing │
                  └────────┬─────────┘
                           │
                           ▼
                  ┌──────────────────┐
                  │ OpenAI Whisper   │
                  │ Speech-to-Text   │
                  └────────┬─────────┘
                           │
                           │ Transcribed Text
                           ▼
                  ┌──────────────────┐
                  │      ESP32       │
                  └────────┬─────────┘
                           │
                           │ SPI
                           ▼
                  ┌──────────────────┐
                  │   OLED Display   │
                  │     Captions     │
                  └──────────────────┘
```

> Note: The repository contains the ESP32 firmware and the Whisper Flask
> server. The exact MQTT-to-server bridge/broker configuration used during
> development is not included in this repository.

---

# 🔧 Hardware

## Main Components

### ESP32

The ESP32 acts as the main embedded controller.

It handles:

- Microphone interfacing
- Audio acquisition
- Sound detection
- Wi-Fi connectivity
- MQTT communication
- OLED display control

### INMP441 Digital Microphone

The INMP441 is used as the digital audio input.

The ESP32 communicates with the microphone using the I²S interface.

The firmware is configured for:

- Sample rate: **16 kHz**
- Sample format: **16-bit**
- Receive mode
- Left channel

### OLED Display

A 128 × 64 OLED display is used to show the generated captions.

The display is connected to the ESP32 using SPI.

---

# 🔌 OLED Wiring

The OLED display uses the following SPI connections:

| OLED Pin | ESP32 Pin | Description |
|----------|-----------|-------------|
| VCC | 3.3V | Power |
| GND | GND | Ground |
| D0 / SCK | GPIO 18 | SPI Clock |
| D1 / MOSI / SDA | GPIO 23 | SPI Data |
| CS | GPIO 5 | Chip Select |
| DC | GPIO 21 | Data/Command |
| RST | GPIO 4 | Reset |

### Wiring Diagram

```text
OLED DISPLAY          ESP32
--------------        ------
VCC   ------------->  3.3V
GND   ------------->  GND
SCK   ------------->  GPIO18
MOSI  ------------->  GPIO23
CS    ------------->  GPIO5
DC    ------------->  GPIO21
RST   ------------->  GPIO4
```

---

# 🎤 INMP441 I²S Configuration

The ESP32 firmware uses the following I²S pins:

| I²S Signal | ESP32 GPIO |
|------------|------------|
| SCK / BCLK | GPIO 33 |
| WS / LRCLK | GPIO 15 |
| SD / DATA | GPIO 35 |

The audio configuration is:

| Parameter | Value |
|-----------|-------|
| Sample Rate | 16,000 Hz |
| Bits per Sample | 16-bit |
| Channel | Left |
| Mode | I²S Master + Receive |

---

# 💻 ESP32 Firmware

The file:

```text
esp32.ino
```

contains the embedded firmware.

The firmware uses the following libraries:

```cpp
#include <driver/i2s.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
```

## Main Firmware Functions

### 1. I²S Audio Acquisition

The ESP32 initializes the I²S peripheral and continuously reads samples
from the digital microphone.

```cpp
i2s_driver_install(...)
i2s_set_pin(...)
i2s_read(...)
```

This provides direct access to the digital audio stream.

---

### 2. Sound Detection

Before recording a complete audio segment, the firmware checks whether
significant sound is present.

The `detectSound()` function:

1. Reads a block of microphone samples.
2. Calculates the average sample value.
3. Calculates the maximum deviation from that average.
4. Compares the result against a threshold.

A sound event is detected when the maximum deviation exceeds the configured
threshold.

This prevents the system from continuously recording when there is no
significant audio activity.

---

### 3. Audio Buffering

The firmware uses an audio buffer:

```cpp
#define BUFFER 1024
int16_t audioBuffer[BUFFER];
```

Audio is read from the I²S interface into this buffer before transmission.

---

### 4. Audio Transmission

When sound is detected, `recordAndSend()` captures multiple blocks of audio.

The firmware publishes the captured audio using the MQTT topic:

```text
esp32/audio
```

An `END` message is sent after the audio segment has been transmitted.

---

### 5. Wi-Fi Connectivity

The ESP32 connects to a Wi-Fi network during startup.

The Wi-Fi credentials are intentionally not included in this public repository.

Configure the following values in the firmware before running:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

---

### 6. MQTT Communication

MQTT is used for message-based communication.

The firmware defines two topics:

```text
esp32/audio
esp32/text
```

`esp32/audio` is used for audio transmission.

`esp32/text` is subscribed to for receiving the generated transcription.

---

### 7. OLED Caption Display

When text is received through MQTT, the callback function processes the
message and displays it on the OLED.

The text is animated across the display to make longer captions readable.

---

# 🧠 AI Speech Recognition

The Python server uses **OpenAI Whisper** for speech recognition.

The Whisper model is loaded using:

```python
model = whisper.load_model("base")
```

The project uses the **Whisper Base** model.

Whisper converts the recorded speech waveform into text.

---

# 🐍 Python Server

The file:

```text
whisper_server.py
```

contains the Flask-based speech recognition server.

The server uses:

- Python
- Flask
- OpenAI Whisper
- NumPy
- Python WAV processing
- Socket/networking utilities

---

## Server Processing Pipeline

The `/transcribe` endpoint accepts raw audio data.

```text
Raw Audio
   ↓
NumPy int16 array
   ↓
Floating-point normalization
   ↓
16-bit PCM WAV
   ↓
16 kHz Mono Audio
   ↓
Whisper
   ↓
Transcription
```

---

## Audio Format

The server saves received audio using:

- Channels: **1 (Mono)**
- Sample width: **16-bit**
- Sample rate: **16 kHz**

The audio is converted into a NumPy array using:

```python
audio_array = np.frombuffer(audio_data, dtype=np.int16)
```

The audio is also normalized to floating-point values for processing and
validation.

---

# 🌐 Flask API

The server exposes the following endpoint:

```text
POST /transcribe
```

It expects raw audio data in the request body.

Example flow:

```text
POST /transcribe
       ↓
Receive audio
       ↓
Validate audio
       ↓
Create WAV file
       ↓
Whisper transcription
       ↓
Return text
```

The server also provides a basic status page at:

```text
/
```

which reports that the server is running and identifies the transcription
endpoint and Whisper model.

---

# 🔄 End-to-End Workflow

The complete operating sequence is:

### Step 1 — Startup

The ESP32 initializes:

- Serial communication
- SPI
- OLED display
- Wi-Fi
- MQTT
- I²S

The OLED displays:

```text
READY
```

---

### Step 2 — Sound Detection

The microphone continuously provides digital audio samples through I²S.

The ESP32 analyzes a small block of samples to determine whether a sound
event has occurred.

---

### Step 3 — Audio Capture

When sound is detected, the ESP32 records multiple blocks of audio.

The OLED displays:

```text
REC...
```

---

### Step 4 — Wireless Communication

The captured audio is transmitted using MQTT through:

```text
esp32/audio
```

---

### Step 5 — Speech Recognition

The audio is processed by the Python speech recognition system.

Whisper converts the speech into text.

---

### Step 6 — Caption Delivery

The generated transcription is returned through the project's text
communication path.

The ESP32 receives the text using:

```text
esp32/text
```

---

### Step 7 — OLED Output

The ESP32 displays the received transcription on the OLED.

The text is horizontally animated so that longer messages can be displayed
on the small screen.

---

# 📁 Repository Structure

```text
real-time-smart-captioning-glasses/
│
├── esp32.ino
├── whisper_server.py
├── demo.mp4
└── README.md
```

### `esp32.ino`

ESP32 firmware responsible for:

- I²S microphone interface
- Sound detection
- Audio capture
- Wi-Fi
- MQTT
- SPI OLED display
- Caption display

### `whisper_server.py`

Python server responsible for:

- Receiving raw audio through the Flask endpoint
- Converting audio data
- Creating WAV files
- Running Whisper
- Returning the transcription

### `demo.mp4`

A demonstration video showing the working prototype.

---

# 🛠️ Software Requirements

## ESP32

Required development environment:

- Arduino IDE or compatible ESP32 development environment
- ESP32 board support package
- Adafruit GFX Library
- Adafruit SSD1306 Library
- PubSubClient Library

The firmware also uses the ESP32 I²S and Wi-Fi APIs.

---

## Python Server

The Python server requires:

```text
Python 3
Flask
openai-whisper
numpy
```

Example installation:

```bash
pip install flask openai-whisper numpy
```

Whisper may also require FFmpeg depending on the environment.

---

# ▶️ Running the Project

## 1. Configure ESP32

Open:

```text
esp32.ino
```

Configure:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```

Configure the MQTT broker address:

```cpp
const char* mqtt_server = "YOUR_MQTT_SERVER";
```

Do not commit real credentials or private configuration values to GitHub.

---

## 2. Start the Whisper Server

Run:

```bash
python whisper_server.py
```

The server starts on:

```text
port 5000
```

and exposes:

```text
POST /transcribe
```

---

## 3. Upload the ESP32 Firmware

Open `esp32.ino` using the Arduino IDE.

Select the appropriate ESP32 board and COM port, then compile and upload
the firmware.

---

## 4. Start the Communication System

Ensure that the MQTT broker and the required communication path between
the ESP32 audio stream and the speech recognition server are available.

Once the ESP32 connects successfully, the OLED displays:

```text
READY
```

---

# 🎥 Demo

A demonstration of the working prototype is included in:

```text
demo.mp4
```

The video demonstrates the live operation of the Smart Captioning Glasses
prototype.

---

# 🚀 Future Improvements

Possible improvements include:

- More compact wearable hardware integration
- Improved noise filtering
- Better voice activity detection
- Lower-latency audio streaming
- More efficient MQTT audio transport
- On-device or edge AI speech recognition
- Support for additional languages
- Improved OLED text rendering
- Power optimization
- Battery-powered operation
- Custom PCB design
- Integration of the electronics directly into the glasses frame

---

# 📚 Key Technologies

| Category | Technology |
|----------|------------|
| Microcontroller | ESP32 |
| Microphone | INMP441 |
| Audio Interface | I²S |
| Display | 128×64 OLED |
| Display Interface | SPI |
| Wireless | Wi-Fi |
| Messaging | MQTT |
| Backend | Python + Flask |
| Audio Processing | NumPy |
| Speech Recognition | OpenAI Whisper |
| Firmware | Arduino C++ |

---

# 👨‍💻 Project Focus

This project demonstrates practical experience across both embedded systems
and AI software.

The embedded side focuses on hardware interfacing, digital audio
acquisition, communication protocols, buffering, and real-time display.

The software side focuses on audio processing, API development, and
AI-powered speech recognition.

The combination of these components forms an end-to-end
**embedded + AI prototype for real-time speech captioning**.