# T-Watch S3 Speaker Enable Test
# Many ESP32 watches require enabling speaker power through GPIO

import network
import urequests as requests
import ujson as json
import time
from machine import I2S, Pin, PWM
import math

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"

def connect_wifi():
    print("=== WIFI CONNECTION ===")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        timeout = 15
        while not wlan.isconnected() and timeout > 0:
            time.sleep(1)
            timeout -= 1
    
    if wlan.isconnected():
        print(f"✅ WiFi: {wlan.ifconfig()[0]}")
        return True
    else:
        print("❌ WiFi failed")
        return False

def try_enable_speaker():
    """Try to enable speaker through various power control pins"""
    print("\n=== SPEAKER ENABLE TEST ===")
    
    # Common power enable pins for ESP32 watches
    power_pins = [4, 5, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33]
    
    enabled_pins = []
    
    for pin_num in power_pins:
        try:
            print(f"Testing power enable on pin {pin_num}...")
            power_pin = Pin(pin_num, Pin.OUT)
            power_pin.on()  # Enable power
            enabled_pins.append((pin_num, power_pin))
            time.sleep(0.1)
            print(f"✅ Pin {pin_num} enabled")
        except Exception as e:
            print(f"❌ Pin {pin_num} failed: {e}")
    
    print(f"✅ Enabled {len(enabled_pins)} power pins")
    return enabled_pins

def test_with_speaker_power():
    """Test audio output with speaker power enabled"""
    print("\n=== AUDIO TEST WITH SPEAKER POWER ===")
    
    # Enable all possible speaker power pins
    power_pins = try_enable_speaker()
    
    try:
        # Test with most likely I2S configuration
        print("Setting up I2S with speaker power enabled...")
        audio_out = I2S(
            0,
            sck=Pin(41),
            ws=Pin(42),
            sd=Pin(2),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=22050,
            ibuf=4096
        )
        
        # Generate loud test tone
        print("🔊 Playing LOUD test tone...")
        tone_duration = 2  # 2 seconds
        tone_freq = 1000   # 1kHz
        sample_rate = 22050
        
        tone_data = bytearray()
        for i in range(sample_rate * tone_duration):
            # Maximum amplitude sine wave
            sample = int(30000 * math.sin(2 * math.pi * tone_freq * i / sample_rate))
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        # Play in chunks
        chunk_size = 1024
        for i in range(0, len(tone_data), chunk_size):
            chunk = tone_data[i:i+chunk_size]
            audio_out.write(chunk)
            time.sleep_ms(10)
        
        time.sleep(3)  # Wait for playback
        audio_out.deinit()
        
        print("✅ Audio test with speaker power complete")
        print("*** DID YOU HEAR THE LOUD BEEP? ***")
        
    except Exception as e:
        print(f"❌ Audio test failed: {e}")
    
    # Keep power pins enabled for next test
    return power_pins

def test_tts_with_speaker_power(power_pins):
    """Test TTS with speaker power enabled"""
    print("\n=== TTS TEST WITH SPEAKER POWER ===")
    
    # Get TTS audio
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": "Hello! Can you hear me now? This is a speaker test!"
    })
    
    try:
        print("🌐 Getting TTS audio...")
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            tts_audio = response.content
            print(f"✅ Got TTS: {len(tts_audio)} bytes")
            
            # Skip WAV header
            if tts_audio[:4] == b'RIFF':
                audio_data = tts_audio[44:]
            else:
                audio_data = tts_audio
            
            # Setup I2S
            audio_out = I2S(
                0,
                sck=Pin(41),
                ws=Pin(42),
                sd=Pin(2),
                mode=I2S.TX,
                bits=16,
                format=I2S.MONO,
                rate=44100,
                ibuf=4096
            )
            
            print("🔊 Playing TTS with MAXIMUM VOLUME...")
            
            # Extreme amplification
            chunk_size = 1024
            for i in range(0, len(audio_data), chunk_size):
                chunk = audio_data[i:i+chunk_size]
                
                amplified = bytearray()
                for j in range(0, len(chunk), 2):
                    if j + 1 < len(chunk):
                        sample = int.from_bytes(chunk[j:j+2], 'little', True)
                        # Maximum amplification
                        sample = max(-32767, min(32767, sample * 10))
                        amplified.extend(sample.to_bytes(2, 'little', True))
                
                audio_out.write(amplified)
                time.sleep_ms(5)
            
            time.sleep(4)  # Wait for playback
            audio_out.deinit()
            
            print("✅ TTS playback complete")
            print("*** DID YOU HEAR THE VOICE? ***")
            
        else:
            print(f"❌ TTS failed: {response.status_code}")
            
    except Exception as e:
        print(f"❌ TTS test failed: {e}")
    finally:
        try:
            response.close()
        except:
            pass

def test_alternative_audio_methods():
    """Test alternative audio output methods"""
    print("\n=== ALTERNATIVE AUDIO METHODS ===")
    
    # Method 1: Try different I2S instances
    for i2s_id in [0, 1]:
        try:
            print(f"Testing I2S instance {i2s_id}...")
            audio_out = I2S(
                i2s_id,
                sck=Pin(41),
                ws=Pin(42),
                sd=Pin(2),
                mode=I2S.TX,
                bits=16,
                format=I2S.MONO,
                rate=16000,
                ibuf=2048
            )
            
            # Simple beep
            beep_data = bytearray()
            for i in range(8000):  # 0.5 seconds
                sample = int(25000 * math.sin(2 * math.pi * 800 * i / 16000))
                beep_data.extend(sample.to_bytes(2, 'little', True))
            
            audio_out.write(beep_data)
            time.sleep(1)
            audio_out.deinit()
            
            print(f"✅ I2S {i2s_id} test complete")
            
        except Exception as e:
            print(f"❌ I2S {i2s_id} failed: {e}")
    
    # Method 2: PWM on audio pins with different frequencies
    audio_pins = [2, 15, 25, 26]
    for pin_num in audio_pins:
        try:
            print(f"Testing PWM audio on pin {pin_num}...")
            pwm = PWM(Pin(pin_num))
            
            # Play different tones
            for freq in [440, 880, 1760]:  # A notes
                pwm.freq(freq)
                pwm.duty_u16(16384)  # 25% duty
                time.sleep(0.3)
            
            pwm.duty_u16(0)
            pwm.deinit()
            print(f"✅ PWM pin {pin_num} test complete")
            
        except Exception as e:
            print(f"❌ PWM pin {pin_num} failed: {e}")

def main():
    print("=== T-WATCH S3 SPEAKER ENABLE TEST ===")
    print("Testing speaker power control and audio output")
    
    if not connect_wifi():
        return
    
    # Test 1: Enable speaker power and test basic audio
    power_pins = test_with_speaker_power()
    
    # Test 2: TTS with speaker power enabled
    test_tts_with_speaker_power(power_pins)
    
    # Test 3: Alternative audio methods
    test_alternative_audio_methods()
    
    print("\n=== RESULTS ===")
    print("If you heard ANY sound, note which method worked!")
    print("If no sound: T-Watch S3 may need external headphones/speaker")
    print("or may not have built-in audio output capability")
    
    # Cleanup - turn off power pins
    for pin_num, pin_obj in power_pins:
        try:
            pin_obj.off()
        except:
            pass

if __name__ == "__main__":
    main()