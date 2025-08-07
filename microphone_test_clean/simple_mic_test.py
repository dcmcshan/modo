import machine
import time

# T-Watch S3 I2S pins
I2S_BCLK = 48
I2S_WCLK = 15
I2S_DIN = 47   # Microphone data pin

def simple_microphone_test():
    """Very simple microphone test - just record and analyze"""
    print("=== Simple Microphone Test ===")
    print("Recording 2 seconds... make some noise!")
    
    try:
        # Setup I2S for recording only
        i2s_in = machine.I2S(1,
                            sck=machine.Pin(I2S_BCLK),
                            ws=machine.Pin(I2S_WCLK),
                            sd=machine.Pin(I2S_DIN),
                            mode=machine.I2S.RX,
                            bits=16,
                            format=machine.I2S.MONO,
                            rate=16000,
                            ibuf=2048)
        
        # Record for 2 seconds
        duration = 2
        samples_needed = 16000 * duration * 2  # 16-bit samples
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        print("🎤 Recording NOW - speak or tap the device!")
        start_time = time.ticks_ms()
        
        while bytes_recorded < samples_needed:
            chunk = bytearray(512)
            bytes_read = i2s_in.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
            
            # Show progress
            if bytes_recorded % 16000 == 0:
                print(".", end="")
            
            # Timeout after 4 seconds
            if time.ticks_diff(time.ticks_ms(), start_time) > 4000:
                break
        
        i2s_in.deinit()
        print(f"\n✅ Recording complete: {bytes_recorded} bytes")
        
        # Analyze the audio data
        if bytes_recorded >= 100:
            print("\n📊 Analyzing audio data...")
            
            # Look at first 1000 samples
            samples_to_check = min(1000, bytes_recorded // 2)
            silent_count = 0
            quiet_count = 0
            loud_count = 0
            max_amplitude = 0
            
            for i in range(0, samples_to_check * 2, 2):
                if i + 1 < bytes_recorded:
                    # Convert to 16-bit signed integer
                    sample = int.from_bytes(audio_buffer[i:i+2], 'little', True)
                    amplitude = abs(sample)
                    max_amplitude = max(max_amplitude, amplitude)
                    
                    if amplitude < 10:
                        silent_count += 1
                    elif amplitude < 1000:
                        quiet_count += 1
                    else:
                        loud_count += 1
            
            print(f"📈 Audio analysis ({samples_to_check} samples):")
            print(f"   Silent (< 10): {silent_count}")
            print(f"   Quiet (10-1000): {quiet_count}")
            print(f"   Loud (> 1000): {loud_count}")
            print(f"   Max amplitude: {max_amplitude}")
            
            # Interpretation
            if max_amplitude < 50:
                print("❌ No significant audio detected - microphone may not be working")
            elif max_amplitude < 500:
                print("⚠️  Very quiet audio detected - microphone may be working but very quiet")
            elif loud_count > samples_to_check * 0.1:
                print("✅ Good audio levels detected - microphone appears to be working!")
            else:
                print("⚠️  Some audio detected but mostly quiet")
            
            # Show some raw sample values
            print(f"\n🔍 First 10 sample values:")
            for i in range(0, min(20, bytes_recorded), 2):
                if i + 1 < bytes_recorded:
                    sample = int.from_bytes(audio_buffer[i:i+2], 'little', True)
                    print(f"   Sample {i//2}: {sample}")
        
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording failed: {e}")
        return None

def test_microphone_pins():
    """Test if microphone responds on different pins"""
    print("\n=== Testing Different Microphone Pins ===")
    
    pins_to_test = [47, 14, 13, 12]  # Common microphone pins
    
    for pin in pins_to_test:
        print(f"\n🎤 Testing pin {pin}...")
        
        try:
            i2s_in = machine.I2S(1,
                                sck=machine.Pin(I2S_BCLK),
                                ws=machine.Pin(I2S_WCLK),
                                sd=machine.Pin(pin),
                                mode=machine.I2S.RX,
                                bits=16,
                                format=machine.I2S.MONO,
                                rate=16000,
                                ibuf=1024)
            
            # Quick 0.5 second test
            test_buffer = bytearray(16000)  # 0.5 seconds
            bytes_read = i2s_in.readinto(test_buffer)
            i2s_in.deinit()
            
            # Quick analysis
            max_val = 0
            for i in range(0, min(1000, len(test_buffer)), 2):
                if i + 1 < len(test_buffer):
                    sample = abs(int.from_bytes(test_buffer[i:i+2], 'little', True))
                    max_val = max(max_val, sample)
            
            print(f"   Pin {pin}: {bytes_read} bytes, max amplitude: {max_val}")
            
        except Exception as e:
            print(f"   Pin {pin}: Error - {str(e)[:50]}...")

# Run the test
if __name__ == "__main__":
    print("🎙️ T-Watch S3 Simple Microphone Test")
    print("This will test basic microphone functionality")
    print("")
    
    # Main microphone test
    recorded_data = simple_microphone_test()
    
    # Pin test
    test_microphone_pins()
    
    print("\n=== Test Summary ===")
    if recorded_data and len(recorded_data) > 1000:
        print("✅ Microphone recording completed successfully")
        print("Check the audio analysis above to see if it's working properly")
    else:
        print("❌ Microphone recording failed or produced no data")
    
    print("\nIf max amplitude was very low, the microphone may not be working")
    print("or may need different pin configuration.")


