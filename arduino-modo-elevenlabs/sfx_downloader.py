#!/usr/bin/env python3
"""
SFX Downloader for Arduino Modo ElevenLabs Project
Downloads and converts sound effects for use with ESP32
"""

import os
import requests
import json
import argparse
from pathlib import Path
import subprocess
import sys

class SFXDownloader:
    def __init__(self, output_dir="sfx"):
        self.output_dir = Path(output_dir)
        self.output_dir.mkdir(exist_ok=True)
        
        # Common SFX categories and URLs
        self.sfx_sources = {
            "freesound": "https://freesound.org/api/search/text/",
            "zapsplat": "https://www.zapsplat.com/",
            "local": "local_files"
        }
        
        # Predefined SFX categories
        self.sfx_categories = {
            "vehicle": [
                "car_start", "car_horn", "engine_idle", "brake_squeal",
                "tire_screech", "motorcycle_rev", "truck_horn"
            ],
            "ui": [
                "button_click", "notification", "success", "error",
                "menu_select", "page_turn", "alert"
            ],
            "nature": [
                "rain", "thunder", "wind", "birds", "water_drop",
                "forest_ambience", "ocean_waves"
            ],
            "mechanical": [
                "gear_shift", "motor_hum", "pump_sound", "valve_open",
                "compressor", "hydraulic", "steam_release"
            ],
            "electronic": [
                "beep", "digital_chime", "data_transfer", "power_on",
                "power_off", "scanning", "processing"
            ]
        }

    def download_from_freesound(self, query, filename, api_key=None):
        """Download SFX from Freesound.org"""
        if not api_key:
            print("Freesound API key required. Please get one from https://freesound.org/apiv2/apply/")
            return False
            
        url = f"{self.sfx_sources['freesound']}?query={query}&token={api_key}"
        
        try:
            response = requests.get(url)
            if response.status_code == 200:
                data = response.json()
                if data['results']:
                    sound_id = data['results'][0]['id']
                    download_url = f"https://freesound.org/apiv2/sounds/{sound_id}/download/"
                    headers = {"Authorization": f"Token {api_key}"}
                    
                    audio_response = requests.get(download_url, headers=headers)
                    if audio_response.status_code == 200:
                        filepath = self.output_dir / f"{filename}.wav"
                        with open(filepath, 'wb') as f:
                            f.write(audio_response.content)
                        print(f"Downloaded: {filepath}")
                        return True
            return False
        except Exception as e:
            print(f"Error downloading from Freesound: {e}")
            return False

    def create_placeholder_sfx(self, filename, duration=1.0, frequency=440):
        """Create a simple placeholder SFX using ffmpeg"""
        try:
            filepath = self.output_dir / f"{filename}.wav"
            cmd = [
                'ffmpeg', '-f', 'lavfi', '-i', 
                f'sine=frequency={frequency}:duration={duration}',
                '-ar', '44100', '-ac', '1', str(filepath), '-y'
            ]
            subprocess.run(cmd, check=True, capture_output=True)
            print(f"Created placeholder: {filepath}")
            return True
        except subprocess.CalledProcessError:
            print("ffmpeg not found. Install ffmpeg to create placeholder sounds.")
            return False
        except Exception as e:
            print(f"Error creating placeholder: {e}")
            return False

    def convert_to_arduino_format(self, input_file, output_file=None):
        """Convert audio file to Arduino-compatible format"""
        if output_file is None:
            output_file = input_file.with_suffix('.h')
            
        try:
            # Convert to 16-bit PCM WAV at 44.1kHz
            temp_wav = input_file.with_suffix('.temp.wav')
            cmd = [
                'ffmpeg', '-i', str(input_file), '-ar', '44100', 
                '-ac', '1', '-f', 's16le', str(temp_wav), '-y'
            ]
            subprocess.run(cmd, check=True, capture_output=True)
            
            # Convert to C header file
            self.wav_to_header(temp_wav, output_file)
            
            # Clean up temp file
            temp_wav.unlink()
            print(f"Converted to Arduino format: {output_file}")
            return True
            
        except subprocess.CalledProcessError:
            print("ffmpeg not found. Install ffmpeg for audio conversion.")
            return False
        except Exception as e:
            print(f"Error converting audio: {e}")
            return False

    def wav_to_header(self, wav_file, header_file):
        """Convert WAV file to C header file"""
        try:
            with open(wav_file, 'rb') as f:
                data = f.read()
            
            # Skip WAV header (44 bytes) and get audio data
            audio_data = data[44:]
            
            # Convert to C array
            array_name = header_file.stem
            with open(header_file, 'w') as f:
                f.write(f"#ifndef {array_name.upper()}_H\n")
                f.write(f"#define {array_name.upper()}_H\n\n")
                f.write(f"// Auto-generated from {wav_file.name}\n")
                f.write(f"// Length: {len(audio_data)} bytes\n\n")
                f.write(f"const unsigned char {array_name}[] = {{\n")
                
                # Write data in hex format
                for i, byte in enumerate(audio_data):
                    if i % 16 == 0:
                        f.write("  ")
                    f.write(f"0x{byte:02x}")
                    if i < len(audio_data) - 1:
                        f.write(", ")
                    if (i + 1) % 16 == 0:
                        f.write("\n")
                
                if len(audio_data) % 16 != 0:
                    f.write("\n")
                f.write("};\n\n")
                f.write(f"const unsigned int {array_name}_len = {len(audio_data)};\n\n")
                f.write("#endif\n")
                
        except Exception as e:
            print(f"Error creating header file: {e}")

    def download_sfx_pack(self, category):
        """Download a complete pack of SFX for a category"""
        if category not in self.sfx_categories:
            print(f"Unknown category: {category}")
            print(f"Available categories: {list(self.sfx_categories.keys())}")
            return
            
        print(f"Downloading SFX pack for category: {category}")
        
        for sfx_name in self.sfx_categories[category]:
            print(f"Processing: {sfx_name}")
            
            # Try to download from online sources first
            success = False
            
            # For now, create placeholder sounds
            # In a real implementation, you'd integrate with actual SFX APIs
            success = self.create_placeholder_sfx(sfx_name)
            
            if success:
                # Convert to Arduino format
                wav_file = self.output_dir / f"{sfx_name}.wav"
                header_file = self.output_dir / f"{sfx_name}.h"
                self.convert_to_arduino_format(wav_file, header_file)

    def list_categories(self):
        """List all available SFX categories"""
        print("Available SFX categories:")
        for category, sfx_list in self.sfx_categories.items():
            print(f"\n{category.upper()}:")
            for sfx in sfx_list:
                print(f"  - {sfx}")

    def create_sfx_index(self):
        """Create an index file for all downloaded SFX"""
        index_file = self.output_dir / "sfx_index.h"
        
        with open(index_file, 'w') as f:
            f.write("#ifndef SFX_INDEX_H\n")
            f.write("#define SFX_INDEX_H\n\n")
            f.write("// Auto-generated SFX index\n\n")
            
            # Include all header files
            for header_file in self.output_dir.glob("*.h"):
                if header_file.name != "sfx_index.h":
                    f.write(f'#include "{header_file.name}"\n')
            
            f.write("\n// SFX definitions\n")
            f.write("typedef struct {\n")
            f.write("    const char* name;\n")
            f.write("    const unsigned char* data;\n")
            f.write("    const unsigned int length;\n")
            f.write("} sfx_t;\n\n")
            
            # Create array of all SFX
            header_files = [f for f in self.output_dir.glob("*.h") if f.name != "sfx_index.h"]
            f.write(f"const sfx_t sfx_library[] = {{\n")
            
            for header_file in header_files:
                sfx_name = header_file.stem
                f.write(f'    {{"{sfx_name}", {sfx_name}, {sfx_name}_len}},\n')
            
            f.write("};\n\n")
            f.write(f"const int sfx_count = {len(header_files)};\n\n")
            f.write("#endif\n")
        
        print(f"Created SFX index: {index_file}")

def main():
    parser = argparse.ArgumentParser(description="SFX Downloader for Arduino Modo ElevenLabs")
    parser.add_argument("--category", "-c", help="SFX category to download")
    parser.add_argument("--list", "-l", action="store_true", help="List available categories")
    parser.add_argument("--output", "-o", default="sfx", help="Output directory")
    parser.add_argument("--create-index", action="store_true", help="Create SFX index file")
    
    args = parser.parse_args()
    
    downloader = SFXDownloader(args.output)
    
    if args.list:
        downloader.list_categories()
    elif args.category:
        downloader.download_sfx_pack(args.category)
        if args.create_index:
            downloader.create_sfx_index()
    elif args.create_index:
        downloader.create_sfx_index()
    else:
        print("No action specified. Use --help for options.")
        print("Example: python sfx_downloader.py --category vehicle")

if __name__ == "__main__":
    main()
