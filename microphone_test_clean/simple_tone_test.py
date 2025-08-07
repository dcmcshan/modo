import network
import time
import machine
import json

# Configure I2S for audio output (T-Watch S3 speaker pins)
i2s = machine.I2S(0,
                  sck=machine.Pin(48),    # BCLK
                  ws=machine.Pin(15),     # WCLK  
                  sd=machine.Pin(46),     # DOUT
                  mode=machine.I2S.TX,
                  bits=16,
                  format=machine.I2S.MONO,
                  rate=22050,             # Lower sample rate
                  ibuf=2048)

def generate_tone(frequency, duration_ms, sample_rate=22050):
    """Generate a simple sine wave tone"""
    import math
    samples = int(sample_rate * duration_ms / 1000)
    audio_data = bytearray(samples * 2)  # 16-bit samples
    
    for i in range(samples):
        # Generate sine wave
        t = i / sample_rate
        sample = int(16383 * math.sin(2 * math.pi * frequency * t))
        
        # Convert to 16-bit signed integer (little endian)
        sample = max(-32767, min(32767, sample))
        audio_data[i*2] = sample & 0xFF
        audio_data[i*2+1] = (sample >> 8) & 0xFF
    
    return bytes(audio_data)

print("=== Simple Tone Test (No Amplification) ===")
print("Playing 1000Hz tone for 1 second...")

# Generate and play a 1000Hz tone for 1 second
tone_data = generate_tone(1000, 1000, 22050)
print(f"Generated {len(tone_data)} bytes of audio data")

# Play the tone with no amplification
i2s.write(tone_data)

print("Tone playback complete!")
print("Audio should be clean and clear with no static")

# Wait a moment then stop I2S
time.sleep(0.5)
i2s.deinit()
print("Test finished")


