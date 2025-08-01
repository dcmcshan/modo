#!/usr/bin/env python3
"""
Generate vehicle sound effects for the T-Watch S3
- Motor sound (engine running)
- Backup beep sound
"""

import wave
import struct
import math
import random

def generate_motor_sound(filename="motor.wav", duration=2.0, sample_rate=44100):
    """Generate a motor/engine sound with varying RPM"""
    
    num_samples = int(sample_rate * duration)
    
    with wave.open(filename, 'w') as wav_file:
        wav_file.setnchannels(1)
        wav_file.setsampwidth(2)
        wav_file.setframerate(sample_rate)
        
        # Base engine frequency (around 100-200 Hz)
        base_freq = 150
        
        for i in range(num_samples):
            # Vary the frequency slightly to simulate engine RPM changes
            time_factor = i / sample_rate
            freq_variation = 20 * math.sin(2 * math.pi * 0.5 * time_factor)  # Slow variation
            current_freq = base_freq + freq_variation
            
            # Generate engine sound with harmonics
            value = 0
            # Fundamental frequency
            value += 0.6 * math.sin(2 * math.pi * current_freq * i / sample_rate)
            # Second harmonic
            value += 0.3 * math.sin(2 * math.pi * current_freq * 2 * i / sample_rate)
            # Third harmonic
            value += 0.1 * math.sin(2 * math.pi * current_freq * 3 * i / sample_rate)
            
            # Add some noise to make it more realistic
            value += 0.05 * (random.random() - 0.5)
            
            # Apply envelope (fade in/out)
            envelope = 1.0
            if i < sample_rate * 0.1:  # Fade in
                envelope = i / (sample_rate * 0.1)
            elif i > num_samples - sample_rate * 0.1:  # Fade out
                envelope = (num_samples - i) / (sample_rate * 0.1)
            
            value *= envelope
            
            # Convert to 16-bit integer
            sample = int(value * 16383)  # Reduced amplitude
            wav_file.writeframes(struct.pack('<h', sample))
    
    print(f"Generated {filename}: {duration}s motor sound")

def generate_backup_beep(filename="backup.wav", duration=1.0, sample_rate=44100):
    """Generate a backup beep sound (like a truck backing up)"""
    
    num_samples = int(sample_rate * duration)
    
    with wave.open(filename, 'w') as wav_file:
        wav_file.setnchannels(1)
        wav_file.setsampwidth(2)
        wav_file.setframerate(sample_rate)
        
        # Backup beep frequency (around 800-1200 Hz)
        beep_freq = 1000
        
        for i in range(num_samples):
            time_factor = i / sample_rate
            
            # Create a pulsing beep sound
            pulse_rate = 2.0  # 2 Hz pulsing
            pulse = 0.5 + 0.5 * math.sin(2 * math.pi * pulse_rate * time_factor)
            
            # Generate the beep tone
            value = pulse * math.sin(2 * math.pi * beep_freq * i / sample_rate)
            
            # Apply envelope
            envelope = 1.0
            if i < sample_rate * 0.05:  # Quick fade in
                envelope = i / (sample_rate * 0.05)
            elif i > num_samples - sample_rate * 0.05:  # Quick fade out
                envelope = (num_samples - i) / (sample_rate * 0.05)
            
            value *= envelope
            
            # Convert to 16-bit integer
            sample = int(value * 16383)
            wav_file.writeframes(struct.pack('<h', sample))
    
    print(f"Generated {filename}: {duration}s backup beep")

def wav_to_c_array(filename, output_filename):
    """Convert WAV file to C array"""
    
    with open(filename, 'rb') as f:
        data = f.read()
    
    # Convert to C array
    c_array = f"const unsigned char {filename.replace('.wav', '_wav')}[] PROGMEM = {{\n"
    
    # Add bytes in groups of 16
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_values = [f"0x{b:02X}" for b in chunk]
        c_array += "  " + ", ".join(hex_values) + ",\n"
    
    # Remove trailing comma and close
    c_array = c_array.rstrip(",\n") + "\n};\n"
    c_array += f"const unsigned int {filename.replace('.wav', '_wav_len')} = {len(data)};\n"
    
    with open(output_filename, 'w') as f:
        f.write(c_array)
    
    print(f"Converted {filename} to {output_filename}")
    print(f"Array size: {len(data)} bytes")

if __name__ == "__main__":
    # Generate vehicle sounds
    generate_motor_sound("motor.wav", duration=2.0)
    generate_backup_beep("backup.wav", duration=1.0)
    
    # Convert to C arrays
    wav_to_c_array("motor.wav", "motor_data.h")
    wav_to_c_array("backup.wav", "backup_data.h")
    
    # Create combined header file
    with open("vehicle_sounds.h", 'w') as f:
        f.write("#ifndef VEHICLE_SOUNDS_H\n")
        f.write("#define VEHICLE_SOUNDS_H\n\n")
        
        # Include motor data
        with open("motor_data.h", 'r') as motor_file:
            f.write(motor_file.read())
        f.write("\n")
        
        # Include backup data
        with open("backup_data.h", 'r') as backup_file:
            f.write(backup_file.read())
        f.write("\n")
        
        f.write("#endif // VEHICLE_SOUNDS_H\n")
    
    print("Created vehicle_sounds.h with all sound data") 