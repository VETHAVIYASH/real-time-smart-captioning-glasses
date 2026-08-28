#!/usr/bin/env python3
"""
Whisper Speech-to-Text Server for ESP32
Receives audio from ESP32, saves WAV permanently,
and transcribes using OpenAI Whisper
"""

from flask import Flask, request
import whisper
import numpy as np
import wave
import os
import datetime
import socket

app = Flask(__name__)

# Load Whisper model
print("Loading Whisper model... (this may take a minute)")
model = whisper.load_model("base")
print("✓ Whisper model loaded\n")

# Create directory for saved WAV files
RECORDINGS_DIR = "recordings"
os.makedirs(RECORDINGS_DIR, exist_ok=True)

@app.route('/transcribe', methods=['POST'])
def transcribe():
    try:
        # Get raw audio data from ESP32
        audio_data = request.data

        if not audio_data:
            return "No audio data received", 400

        # Convert bytes to numpy array (16-bit PCM)
        audio_array = np.frombuffer(audio_data, dtype=np.int16)

        # Normalize (not mandatory, but useful for validation)
        audio_float = audio_array.astype(np.float32) / 32768.0

        # Create timestamped filename
        timestamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
        wav_path = os.path.join(RECORDINGS_DIR, f"audio_{timestamp}.wav")

        # Save WAV permanently
        with wave.open(wav_path, 'wb') as wav_file:
            wav_file.setnchannels(1)      # Mono
            wav_file.setsampwidth(2)      # 16-bit
            wav_file.setframerate(16000)  # 16 kHz
            wav_file.writeframes(audio_data)

        print(f"💾 Saved WAV: {wav_path}")

        # Transcribe with Whisper
        print("🎤 Transcribing...")
        result = model.transcribe(wav_path, language='en', fp16=False)
        transcription = result["text"].strip()

        print(f"📝 Transcription: {transcription}\n")

        return transcription, 200

    except Exception as e:
        print(f"❌ Error: {e}")
        return f"Error: {e}", 500


@app.route('/', methods=['GET'])
def home():
    return """
    <h1>Whisper Speech-to-Text Server</h1>
    <p>Status: Running</p>
    <p>Endpoint: POST /transcribe</p>
    <p>Model: Whisper Base</p>
    """, 200


if __name__ == '__main__':
    print("=" * 50)
    print("🚀 Starting Whisper Speech-to-Text Server")
    print("=" * 50)

    hostname = socket.gethostname()
    local_ip = socket.gethostbyname(hostname)

    print("Send audio to:")
    print(f"  → http://{local_ip}:5000/transcribe")
    print("=" * 50)

    app.run(host='0.0.0.0', port=5000, debug=False)
