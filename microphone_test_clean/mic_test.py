import machine
import time

# T-Watch S3 I2S pins
I2S_BCLK = 48
I2S_WCLK = 15
I2S_DOUT = 46  # Speaker
I2S_DIN = 47   # Microphone

def test_microphone():
    """Simple microphone test - record and playback immediately"""
    print("=== Microphone Test ===")
    print("Testing if microphone recording works...")
    
    # Test 1: Record some audio
    print("\n🎤 Recording 3 seconds of audio...")
    print("Make some noise near the device!")
    
    try:
        # Setup I2S for recording
        i2s_in = machine.I2S(1,
                            sck=machine.Pin(I2S_BCLK),
                            ws=machine.Pin(I2S_WCLK),
                            sd=machine.Pin(I2S_DIN),
                            mode=machine.I2S.RX,
                            bits=16,
                            format=machine.I2S.MONO,
                            rate=16000,
                            ibuf=4096)
        
        # Record for 3 seconds
        duration = 3
        samples_needed = 16000 * duration * 2  # 16-bit samples
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        print("Recording NOW...")
        start_time = time.ticks_ms()
        
        while bytes_recorded < samples_needed:
            chunk = bytearray(1024)
            bytes_read = i2s_in.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
            
            # Timeout
            if time.ticks_diff(time.ticks_ms(), start_time) > 5000:  # 5 second timeout
                break
        
        i2s_in.deinit()
        print(f"✅ Recorded {bytes_recorded} bytes")
        
        # Analyze the recording
        if bytes_recorded > 100:
            # Check if we got actual audio data (not just silence/static)
            sample_count = 0
            non_zero_count = 0
            
            for i in range(0, min(1000, bytes_recorded), 2):
                if i + 1 < bytes_recorded:
                    sample = int.from_bytes(audio_buffer[i:i+2], 'little', True)
                    sample_count += 1
                    if abs(sample) > 100:  # Non-trivial audio
                        non_zero_count += 1
            
            print(f"📊 Audio analysis: {non_zero_count}/{sample_count} non-silent samples")
            
            if non_zero_count > sample_count * 0.1:  # At least 10% non-silent
                print("✅ Recording contains audio data")
            else:
                print("❌ Recording appears to be mostly silence")
        
        # Test 2: Play back what we recorded
        print("\n🔊 Playing back recorded audio...")
        time.sleep(1)
        
        try:
            # Setup I2S for playback
            i2s_out = machine.I2S(0,
                                 sck=machine.Pin(I2S_BCLK),
                                 ws=machine.Pin(I2S_WCLK),
                                 sd=machine.Pin(I2S_DOUT),
                                 mode=machine.I2S.TX,
                                 bits=16,
                                 format=machine.I2S.MONO,
                                 rate=16000,
                                 ibuf=2048)
            
            # Play back the recorded audio
            chunk_size = 512
            for i in range(0, bytes_recorded, chunk_size):
                chunk = audio_buffer[i:i+chunk_size]
                if len(chunk) % 2 != 0:
                    chunk = chunk[:-1]
                i2s_out.write(chunk)
                time.sleep_ms(1)
            
            time.sleep(1)
            i2s_out.deinit()
            print("✅ Playback complete")
            
        except Exception as e:
            print(f"❌ Playback error: {e}")
        
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording error: {e}")
        return None

def test_different_pins():
    """Test different microphone pin configurations"""
    print("\n=== Testing Different Microphone Pins ===")
    
    # Try different common microphone pins
    mic_pins_to_test = [47, 14, 13, 12, 2, 4]
    
    for mic_pin in mic_pins_to_test:
        print(f"\n🎤 Testing microphone on pin {mic_pin}...")
        
        try:
            i2s_in = machine.I2S(1,
                                sck=machine.Pin(I2S_BCLK),
                                ws=machine.Pin(I2S_WCLK),
                                sd=machine.Pin(mic_pin),
                                mode=machine.I2S.RX,
                                bits=16,
                                format=machine.I2S.MONO,
                                rate=16000,
                                ibuf=2048)
            
            # Quick test - record for 1 second
            test_buffer = bytearray(32000)  # 1 second at 16kHz, 16-bit
            bytes_read = i2s_in.readinto(test_buffer)
            
            i2s_in.deinit()
            
            # Quick analysis
            non_zero = sum(1 for i in range(0, min(1000, len(test_buffer)), 2) 
                          if i + 1 < len(test_buffer) and 
                          abs(int.from_bytes(test_buffer[i:i+2], 'little', True)) > 50)
            
            print(f"Pin {mic_pin}: {bytes_read} bytes read, {non_zero} non-zero samples")
            
        except Exception as e:
            print(f"Pin {mic_pin}: Error - {e}")

# Run the tests
if __name__ == "__main__":
    print("🎙️ T-Watch S3 Microphone Diagnostic Test")
    print("This will test if the microphone is working properly")
    print("")
    
    # Test current configuration
    recorded_audio = test_microphone()
    
    # Test different pins
    test_different_pins()
    
    print("\n=== Test Complete ===")
    print("If playback was static, the microphone may not be working")
    print("If playback was clear, the microphone is working correctly")


