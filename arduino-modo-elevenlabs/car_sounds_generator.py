#!/usr/bin/env python3
"""
Car Sounds Generator for Arduino Modo ElevenLabs Project
Generates realistic car sound effects using synthesis
"""

import os
import numpy as np
import argparse
from pathlib import Path
import subprocess
import sys

class CarSoundsGenerator:
    def __init__(self, output_dir="car_sounds"):
        self.output_dir = Path(output_dir)
        self.output_dir.mkdir(exist_ok=True)
        
        # Car sound parameters
        self.sample_rate = 44100
        
        # Car sound definitions
        self.car_sounds = {
            "ignition": {
                "duration": 2.0,
                "frequencies": [80, 120, 200],
                "envelope": "attack_decay",
                "description": "Engine ignition sound"
            },
            "acceleration": {
                "duration": 3.0,
                "frequencies": [100, 150, 250, 400],
                "envelope": "ramp_up",
                "description": "Engine acceleration sound"
            },
            "braking": {
                "duration": 1.5,
                "frequencies": [200, 300, 500],
                "envelope": "ramp_down",
                "description": "Brake application sound"
            },
            "backup": {
                "duration": 2.0,
                "frequencies": [400, 600, 800],
                "envelope": "pulse",
                "description": "Backup beeper sound"
            },
            "idling": {
                "duration": 4.0,
                "frequencies": [60, 90, 120],
                "envelope": "steady",
                "description": "Engine idling sound"
            },
            "engine_start": {
                "duration": 3.0,
                "frequencies": [50, 100, 150, 200],
                "envelope": "startup",
                "description": "Engine startup sequence"
            },
            "gear_shift": {
                "duration": 0.5,
                "frequencies": [300, 500, 700],
                "envelope": "quick",
                "description": "Gear shift sound"
            },
            "horn": {
                "duration": 1.0,
                "frequencies": [400, 500],
                "envelope": "square",
                "description": "Car horn sound"
            },
            "tire_screech": {
                "duration": 2.0,
                "frequencies": [800, 1200, 1600],
                "envelope": "noise_burst",
                "description": "Tire screeching sound"
            }
        }

    def generate_sine_wave(self, frequency, duration, amplitude=0.3):
        """Generate a sine wave"""
        t = np.linspace(0, duration, int(self.sample_rate * duration), False)
        return amplitude * np.sin(2 * np.pi * frequency * t)

    def generate_square_wave(self, frequency, duration, amplitude=0.3):
        """Generate a square wave"""
        t = np.linspace(0, duration, int(self.sample_rate * duration), False)
        return amplitude * np.sign(np.sin(2 * np.pi * frequency * t))

    def generate_noise(self, duration, amplitude=0.2):
        """Generate white noise"""
        samples = int(self.sample_rate * duration)
        return amplitude * np.random.uniform(-1, 1, samples)

    def apply_envelope(self, audio, envelope_type):
        """Apply different envelope types to audio"""
        samples = len(audio)
        
        if envelope_type == "attack_decay":
            # Quick attack, slow decay
            attack_samples = int(0.1 * samples)
            decay_samples = int(0.3 * samples)
            
            envelope = np.ones(samples)
            envelope[:attack_samples] = np.linspace(0, 1, attack_samples)
            envelope[-decay_samples:] = np.linspace(1, 0, decay_samples)
            
        elif envelope_type == "ramp_up":
            # Gradual increase
            envelope = np.linspace(0.3, 1.0, samples)
            
        elif envelope_type == "ramp_down":
            # Gradual decrease
            envelope = np.linspace(1.0, 0.3, samples)
            
        elif envelope_type == "pulse":
            # Pulsing effect
            t = np.linspace(0, 4*np.pi, samples)
            envelope = 0.5 + 0.5 * np.sin(t)
            
        elif envelope_type == "steady":
            # Steady with slight variation
            t = np.linspace(0, 2*np.pi, samples)
            envelope = 0.8 + 0.2 * np.sin(t * 0.5)
            
        elif envelope_type == "startup":
            # Startup sequence
            envelope = np.ones(samples)
            # Initial burst
            burst_samples = int(0.1 * samples)
            envelope[:burst_samples] = np.linspace(0, 1.5, burst_samples)
            # Settle to idle
            settle_samples = int(0.3 * samples)
            envelope[burst_samples:burst_samples+settle_samples] = np.linspace(1.5, 0.8, settle_samples)
            
        elif envelope_type == "quick":
            # Quick attack and release
            attack_samples = int(0.05 * samples)
            release_samples = int(0.2 * samples)
            
            envelope = np.ones(samples)
            envelope[:attack_samples] = np.linspace(0, 1, attack_samples)
            envelope[-release_samples:] = np.linspace(1, 0, release_samples)
            
        elif envelope_type == "square":
            # Square wave envelope
            envelope = np.ones(samples)
            
        elif envelope_type == "noise_burst":
            # Noise burst with fade
            attack_samples = int(0.1 * samples)
            release_samples = int(0.3 * samples)
            
            envelope = np.ones(samples)
            envelope[:attack_samples] = np.linspace(0, 1, attack_samples)
            envelope[-release_samples:] = np.linspace(1, 0, release_samples)
            
        else:
            envelope = np.ones(samples)
            
        return audio * envelope

    def generate_car_sound(self, sound_name):
        """Generate a specific car sound"""
        if sound_name not in self.car_sounds:
            print(f"Unknown car sound: {sound_name}")
            return None
            
        sound_config = self.car_sounds[sound_name]
        duration = sound_config["duration"]
        frequencies = sound_config["frequencies"]
        envelope_type = sound_config["envelope"]
        
        print(f"Generating {sound_name}: {sound_config['description']}")
        
        # Generate base audio
        if envelope_type == "noise_burst":
            # For tire screech, use noise
            audio = self.generate_noise(duration)
        else:
            # For other sounds, combine multiple frequencies
            audio = np.zeros(int(self.sample_rate * duration))
            for i, freq in enumerate(frequencies):
                if sound_name == "horn":
                    # Horn uses square wave
                    wave = self.generate_square_wave(freq, duration, 0.2)
                else:
                    # Others use sine waves
                    wave = self.generate_sine_wave(freq, duration, 0.15)
                audio += wave
        
        # Apply envelope
        audio = self.apply_envelope(audio, envelope_type)
        
        # Normalize
        audio = audio / np.max(np.abs(audio)) * 0.8
        
        return audio

    def save_audio(self, audio, filename):
        """Save audio as WAV file"""
        try:
            import soundfile as sf
            filepath = self.output_dir / f"{filename}.wav"
            sf.write(filepath, audio, self.sample_rate)
            print(f"Saved: {filepath}")
            return filepath
        except ImportError:
            print("soundfile not available, using scipy...")
            try:
                from scipy.io import wavfile
                filepath = self.output_dir / f"{filename}.wav"
                wavfile.write(filepath, self.sample_rate, audio.astype(np.float32))
                print(f"Saved: {filepath}")
                return filepath
            except ImportError:
                print("Neither soundfile nor scipy available. Install one to save audio files.")
                return None

    def convert_to_arduino_format(self, wav_file, header_file=None):
        """Convert WAV file to Arduino header format"""
        if header_file is None:
            header_file = wav_file.with_suffix('.h')
            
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
            f.write(f"// Auto-generated car sound: {array_name}\n")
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

    def generate_all_car_sounds(self):
        """Generate all car sounds"""
        print("Generating all car sounds...")
        
        for sound_name in self.car_sounds.keys():
            audio = self.generate_car_sound(sound_name)
            if audio is not None:
                wav_file = self.save_audio(audio, sound_name)
                if wav_file:
                    header_file = wav_file.with_suffix('.h')
                    self.convert_to_arduino_format(wav_file, header_file)

    def create_car_sounds_index(self):
        """Create an index file for all car sounds"""
        index_file = self.output_dir / "car_sounds_index.h"
        
        with open(index_file, 'w') as f:
            f.write("#ifndef CAR_SOUNDS_INDEX_H\n")
            f.write("#define CAR_SOUNDS_INDEX_H\n\n")
            f.write("// Auto-generated car sounds index\n\n")
            
            # Include all header files
            for header_file in self.output_dir.glob("*.h"):
                if header_file.name != "car_sounds_index.h":
                    f.write(f'#include "{header_file.name}"\n')
            
            f.write("\n// Car sound definitions\n")
            f.write("typedef struct {\n")
            f.write("    const char* name;\n")
            f.write("    const int16_t* data;\n")
            f.write("    const unsigned int length;\n")
            f.write("} car_sound_t;\n\n")
            
            # Create array of all car sounds
            header_files = [f for f in self.output_dir.glob("*.h") if f.name != "car_sounds_index.h"]
            f.write(f"const car_sound_t car_sounds[] = {{\n")
            
            for header_file in header_files:
                sound_name = header_file.stem
                f.write(f'    {{"{sound_name}", {sound_name}, {sound_name}_len}},\n')
            
            f.write("};\n\n")
            f.write(f"const int car_sounds_count = {len(header_files)};\n\n")
            f.write("#endif\n")
        
        print(f"Created car sounds index: {index_file}")

def main():
    parser = argparse.ArgumentParser(description="Car Sounds Generator for Arduino Modo ElevenLabs")
    parser.add_argument("--sound", "-s", help="Generate specific car sound")
    parser.add_argument("--all", "-a", action="store_true", help="Generate all car sounds")
    parser.add_argument("--output", "-o", default="car_sounds", help="Output directory")
    parser.add_argument("--create-index", action="store_true", help="Create car sounds index file")
    parser.add_argument("--list", "-l", action="store_true", help="List available car sounds")
    
    args = parser.parse_args()
    
    generator = CarSoundsGenerator(args.output)
    
    if args.list:
        print("Available car sounds:")
        for sound_name, config in generator.car_sounds.items():
            print(f"  - {sound_name}: {config['description']}")
    elif args.sound:
        audio = generator.generate_car_sound(args.sound)
        if audio is not None:
            wav_file = generator.save_audio(audio, args.sound)
            if wav_file:
                generator.convert_to_arduino_format(wav_file)
    elif args.all:
        generator.generate_all_car_sounds()
        if args.create_index:
            generator.create_car_sounds_index()
    elif args.create_index:
        generator.create_car_sounds_index()
    else:
        print("No action specified. Use --help for options.")
        print("Example: python car_sounds_generator.py --all")

if __name__ == "__main__":
    main()
