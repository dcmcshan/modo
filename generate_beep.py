#!/usr/bin/env python3
"""
Generate a simple beep WAV file for the T-Watch S3
"""

import wave
import struct
import math

def generate_beep_wav(filename="beep.wav", duration=0.5, frequency=800, sample_rate=44100):
    """Generate a simple beep sound as a WAV file"""
    
    # Calculate number of samples
    num_samples = int(sample_rate * duration)
    
    # Create WAV file
    with wave.open(filename, 'w') as wav_file:
        # Set parameters: 1 channel, 2 bytes per sample, sample rate
        wav_file.setnchannels(1)
        wav_file.setsampwidth(2)
        wav_file.setframerate(sample_rate)
        
        # Generate sine wave samples
        for i in range(num_samples):
            # Generate sine wave
            value = math.sin(2 * math.pi * frequency * i / sample_rate)
            # Convert to 16-bit integer
            sample = int(value * 32767)
            # Write to file
            wav_file.writeframes(struct.pack('<h', sample))
    
    print(f"Generated {filename}: {duration}s beep at {frequency}Hz")

def wav_to_c_array(filename="beep.wav", output_filename="beep_data.h"):
    """Convert WAV file to C array"""
    
    with open(filename, 'rb') as f:
        data = f.read()
    
    # Convert to C array
    c_array = "const unsigned char beep_wav[] PROGMEM = {\n"
    
    # Add bytes in groups of 16
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_values = [f"0x{b:02X}" for b in chunk]
        c_array += "  " + ", ".join(hex_values) + ",\n"
    
    # Remove trailing comma and close
    c_array = c_array.rstrip(",\n") + "\n};\n"
    c_array += f"const unsigned int beep_wav_len = {len(data)};\n"
    
    with open(output_filename, 'w') as f:
        f.write(c_array)
    
    print(f"Converted {filename} to {output_filename}")
    print(f"Array size: {len(data)} bytes")

if __name__ == "__main__":
    # Generate beep WAV file
    generate_beep_wav("beep.wav", duration=0.3, frequency=800)
    
    # Convert to C array
    wav_to_c_array("beep.wav", "beep_data.h") 