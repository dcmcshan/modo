#!/usr/bin/env python3
"""
TTS Generator for Arduino Modo ElevenLabs Project
Generates text-to-speech audio files using ElevenLabs API
"""

import os
import requests
import json
import argparse
from pathlib import Path
import subprocess
import sys
import numpy as np

class TTSGenerator:
    def __init__(self, output_dir="tts_audio", api_key=None):
        self.output_dir = Path(output_dir)
        self.output_dir.mkdir(exist_ok=True)
        
        # ElevenLabs API settings
        self.api_key = api_key or "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
        self.base_url = "https://api.elevenlabs.io/v1/text-to-speech"
        self.voice_id = "21m00Tcm4TlvDq8ikWAM"  # Rachel voice
        
        # Sample rate for audio processing
        self.sample_rate = 44100
        
        # Predefined phrases for Modo
        self.modo_phrases = {
            "hello_modo": "Hello, modo",
            "lets_go": "Let's go",
            "slow_down": "Slow down", 
            "backing_up": "Backing up"
        }

    def text_to_speech(self, text, filename, voice_id=None):
        """Generate TTS audio using ElevenLabs API"""
        if voice_id is None:
            voice_id = self.voice_id
            
        url = f"{self.base_url}/{voice_id}"
        
        headers = {
            "Accept": "audio/mpeg",
            "Content-Type": "application/json",
            "xi-api-key": self.api_key
        }
        
        data = {
            "text": text,
            "model_id": "eleven_multilingual_v2",
            "output_format": "mp3_44100_128"
        }
        
        print(f"Generating TTS for: '{text}'")
        
        try:
            response = requests.post(url, headers=headers, json=data)
            
            if response.status_code == 200:
                # Save MP3 file
                mp3_file = self.output_dir / f"{filename}.mp3"
                with open(mp3_file, 'wb') as f:
                    f.write(response.content)
                print(f"Saved MP3: {mp3_file}")
                
                # Convert to WAV
                wav_file = self.output_dir / f"{filename}.wav"
                self.convert_mp3_to_wav(mp3_file, wav_file)
                
                # Convert to Arduino header
                header_file = self.output_dir / f"{filename}.h"
                self.convert_to_arduino_format(wav_file, header_file)
                
                return True
            else:
                print(f"Error: {response.status_code}")
                print(f"Response: {response.text}")
                return False
                
        except Exception as e:
            print(f"Error generating TTS: {e}")
            return False

    def convert_mp3_to_wav(self, mp3_file, wav_file):
        """Convert MP3 to WAV using ffmpeg"""
        try:
            cmd = [
                'ffmpeg', '-i', str(mp3_file), 
                '-ar', str(self.sample_rate),
                '-ac', '1',
                '-f', 'wav',
                str(wav_file),
                '-y'
            ]
            subprocess.run(cmd, check=True, capture_output=True)
            print(f"Converted to WAV: {wav_file}")
            return True
        except subprocess.CalledProcessError:
            print("ffmpeg not found. Install ffmpeg for audio conversion.")
            return False
        except Exception as e:
            print(f"Error converting MP3 to WAV: {e}")
            return False

    def convert_to_arduino_format(self, wav_file, header_file):
        """Convert WAV file to Arduino header format"""
        try:
            # Read WAV file
            import soundfile as sf
            audio, sample_rate = sf.read(wav_file)
        except ImportError:
            try:
                from scipy.io import wavfile
                sample_rate, audio = wavfile.read(wav_file)
            except ImportError:
                print("Cannot read WAV file without soundfile or scipy")
                return False
        
        # Convert to 16-bit PCM
        audio_16bit = (audio * 32767).astype(np.int16)
        
        # Create header file
        with open(header_file, 'w') as f:
            array_name = header_file.stem
            f.write(f"#ifndef {array_name.upper()}_H\n")
            f.write(f"#define {array_name.upper()}_H\n\n")
            f.write(f"// Auto-generated TTS: {array_name}\n")
            f.write(f"// Sample rate: {sample_rate} Hz\n")
            f.write(f"// Length: {len(audio_16bit)} samples\n\n")
            f.write(f"const int16_t {array_name}[] = {{\n")
            
            # Write data
            for i, sample in enumerate(audio_16bit):
                if i % 16 == 0:
                    f.write("  ")
                f.write(f"{sample}")
                if i < len(audio_16bit) - 1:
                    f.write(", ")
                if (i + 1) % 16 == 0:
                    f.write("\n")
            
            if len(audio_16bit) % 16 != 0:
                f.write("\n")
            f.write("};\n\n")
            f.write(f"const unsigned int {array_name}_len = {len(audio_16bit)};\n\n")
            f.write("#endif\n")
        
        print(f"Converted to Arduino format: {header_file}")
        return True

    def generate_modo_phrases(self):
        """Generate TTS for all predefined Modo phrases"""
        print("Generating TTS for Modo phrases...")
        
        for phrase_id, text in self.modo_phrases.items():
            success = self.text_to_speech(text, phrase_id)
            if not success:
                print(f"Failed to generate TTS for: {text}")
        
        # Create index file
        self.create_tts_index()

    def create_tts_index(self):
        """Create an index file for all TTS audio"""
        index_file = self.output_dir / "tts_index.h"
        
        with open(index_file, 'w') as f:
            f.write("#ifndef TTS_INDEX_H\n")
            f.write("#define TTS_INDEX_H\n\n")
            f.write("// Auto-generated TTS index\n\n")
            
            # Include all header files
            for header_file in self.output_dir.glob("*.h"):
                if header_file.name != "tts_index.h":
                    f.write(f'#include "{header_file.name}"\n')
            
            f.write("\n// TTS definitions\n")
            f.write("typedef struct {\n")
            f.write("    const char* name;\n")
            f.write("    const char* text;\n")
            f.write("    const int16_t* data;\n")
            f.write("    const unsigned int length;\n")
            f.write("} tts_audio_t;\n\n")
            
            # Create array of all TTS audio
            header_files = [f for f in self.output_dir.glob("*.h") if f.name != "tts_index.h"]
            f.write(f"const tts_audio_t tts_library[] = {{\n")
            
            for header_file in header_files:
                phrase_name = header_file.stem
                text = self.modo_phrases.get(phrase_name, "Unknown")
                f.write(f'    {{"{phrase_name}", "{text}", {phrase_name}, {phrase_name}_len}},\n')
            
            f.write("};\n\n")
            f.write(f"const int tts_count = {len(header_files)};\n\n")
            f.write("#endif\n")
        
        print(f"Created TTS index: {index_file}")

    def list_voices(self):
        """List available ElevenLabs voices"""
        url = "https://api.elevenlabs.io/v1/voices"
        headers = {"xi-api-key": self.api_key}
        
        try:
            response = requests.get(url, headers=headers)
            if response.status_code == 200:
                voices = response.json()
                print("Available voices:")
                for voice in voices['voices']:
                    print(f"  - {voice['name']} (ID: {voice['voice_id']})")
            else:
                print(f"Error fetching voices: {response.status_code}")
        except Exception as e:
            print(f"Error listing voices: {e}")

def main():
    parser = argparse.ArgumentParser(description="TTS Generator for Arduino Modo ElevenLabs")
    parser.add_argument("--text", "-t", help="Generate TTS for specific text")
    parser.add_argument("--filename", "-f", help="Output filename (without extension)")
    parser.add_argument("--modo", "-m", action="store_true", help="Generate all Modo phrases")
    parser.add_argument("--output", "-o", default="tts_audio", help="Output directory")
    parser.add_argument("--api-key", help="ElevenLabs API key")
    parser.add_argument("--voices", "-v", action="store_true", help="List available voices")
    parser.add_argument("--create-index", action="store_true", help="Create TTS index file")
    
    args = parser.parse_args()
    
    generator = TTSGenerator(args.output, args.api_key)
    
    if args.voices:
        generator.list_voices()
    elif args.text and args.filename:
        generator.text_to_speech(args.text, args.filename)
    elif args.modo:
        generator.generate_modo_phrases()
    elif args.create_index:
        generator.create_tts_index()
    else:
        print("No action specified. Use --help for options.")
        print("Example: python tts_generator_fixed.py --modo")

if __name__ == "__main__":
    main()
