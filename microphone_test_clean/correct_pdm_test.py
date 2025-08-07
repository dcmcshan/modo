import machine
import time

# Correct T-Watch S3 PDM Microphone Pins (from your image)
PDM_CLK_PIN = 44  # IO44 - PDM Clock
PDM_DATA_PIN = 47  # IO47 - PDM Data

# T-Watch S3 Speaker I2S pins (we know these work)
I2S_BCLK = 48
I2S_WCLK = 15
I2S_DOUT = 46

def test_pdm_microphone():
    """Test PDM microphone with correct pins"""
    print("=== PDM Microphone Test (Correct Pins) ===")
    print(f"PDM CLK: {PDM_CLK_PIN}, PDM DATA: {PDM_DATA_PIN}")
    
    try:
        # Try PDM microphone configuration
        # Note: ESP32-S3 PDM is typically on I2S0
        i2s_mic = machine.I2S(0,  # I2S0 for PDM microphone
                             sck=machine.Pin(PDM_CLK_PIN),   # PDM Clock
                             ws=machine.Pin(PDM_CLK_PIN),    # Same as clock for PDM
                             sd=machine.Pin(PDM_DATA_PIN),   # PDM Data
                             mode=machine.I2S.RX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=4096)
        
        print("✅ PDM I2S initialized successfully")
        
        # Record 3 seconds of audio
        print("🎤 Recording 3 seconds with PDM microphone...")
        print("Make noise near the device!")
        
        duration = 3
        samples_needed = 16000 * duration * 2  # 16-bit samples
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        start_time = time.ticks_ms()
        while bytes_recorded < samples_needed:
            chunk = bytearray(1024)
            bytes_read = i2s_mic.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
                
                # Show progress
                if bytes_recorded % 16000 == 0:
                    print(".", end="")
            
            # Timeout after 5 seconds
            if time.ticks_diff(time.ticks_ms(), start_time) > 5000:
                break
        
        i2s_mic.deinit()
        print(f"\n✅ PDM Recording complete: {bytes_recorded} bytes")
        
        # Analyze the PDM audio data
        if bytes_recorded >= 100:
            print("📊 Analyzing PDM audio data...")
            
            # Check first 1000 samples
            samples_to_check = min(500, bytes_recorded // 2)
            silent_count = 0
            active_count = 0
            max_amplitude = 0
            
            for i in range(0, samples_to_check * 2, 2):
                if i + 1 < bytes_recorded:
                    sample = int.from_bytes(audio_buffer[i:i+2], 'little', True)
                    amplitude = abs(sample)
                    max_amplitude = max(max_amplitude, amplitude)
                    
                    if amplitude < 100:
                        silent_count += 1
                    else:
                        active_count += 1
            
            print(f"📈 PDM Analysis ({samples_to_check} samples):")
            print(f"   Silent samples: {silent_count}")
            print(f"   Active samples: {active_count}")
            print(f"   Max amplitude: {max_amplitude}")
            
            if max_amplitude > 1000:
                print("✅ Good PDM audio detected!")
                return audio_buffer[:bytes_recorded]
            elif max_amplitude > 100:
                print("⚠️ Weak PDM audio detected")
                return audio_buffer[:bytes_recorded]
            else:
                print("❌ No significant PDM audio detected")
                return None
        
        return audio_buffer[:bytes_recorded] if bytes_recorded > 0 else None
        
    except Exception as e:
        print(f"❌ PDM microphone test failed: {e}")
        return None

def playback_recorded_audio(audio_data):
    """Play back the recorded PDM audio"""
    if not audio_data or len(audio_data) < 1000:
        print("❌ No audio data to play back")
        return
    
    print("🔊 Playing back recorded PDM audio...")
    
    try:
        # Setup I2S for playback (we know this works)
        i2s_out = machine.I2S(1,  # I2S1 for speaker
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play the recorded audio
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(1)
        i2s_out.deinit()
        print("✅ PDM audio playback complete")
        
    except Exception as e:
        print(f"❌ Playback failed: {e}")

def main():
    print("🎙️ T-Watch S3 PDM Microphone Test")
    print("Using correct pins from hardware documentation:")
    print(f"PDM Clock: GPIO {PDM_CLK_PIN}")
    print(f"PDM Data:  GPIO {PDM_DATA_PIN}")
    print()
    
    # Test PDM microphone
    recorded_audio = test_pdm_microphone()
    
    if recorded_audio:
        print("\n🔊 Testing playback of recorded audio...")
        playback_recorded_audio(recorded_audio)
        
        print("\n✅ PDM microphone test completed successfully!")
        print("If you heard your voice played back, the PDM microphone is working!")
    else:
        print("\n❌ PDM microphone test failed")
        print("The microphone may not be working or needs different configuration")

if __name__ == "__main__":
    main()


