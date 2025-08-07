# Simple Audio Test for T-Watch S3 MicroPython
# Test different I2S configurations to find working audio

import network
import urequests as requests
import ujson as json
import time
import gc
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

def test_pwm_beep():
    """Test basic PWM audio output first"""
    print("\n=== PWM BEEP TEST ===")
    try:
        # Try different pins that might be connected to speaker/buzzer
        test_pins = [2, 15, 16, 17, 18, 19]
        
        for pin_num in test_pins:
            try:
                print(f"Testing PWM on pin {pin_num}...")
                pwm = PWM(Pin(pin_num))
                pwm.freq(1000)  # 1kHz tone
                pwm.duty_u16(32768)  # 50% duty cycle
                time.sleep(0.5)
                pwm.duty_u16(0)  # Turn off
                pwm.deinit()
                print(f"✅ PWM test on pin {pin_num} complete")
                time.sleep(0.5)
            except Exception as e:
                print(f"❌ Pin {pin_num} failed: {e}")
        
        return True
    except Exception as e:
        print(f"❌ PWM test failed: {e}")
        return False

def test_i2s_configurations():
    """Test different I2S pin configurations"""
    print("\n=== I2S CONFIGURATION TEST ===")
    
    # Different possible I2S configurations for T-Watch S3
    configs = [
        {"name": "Config 1", "sck": 41, "ws": 42, "sd": 2},
        {"name": "Config 2", "sck": 14, "ws": 15, "sd": 2},
        {"name": "Config 3", "sck": 26, "ws": 25, "sd": 33},
        {"name": "Config 4", "sck": 12, "ws": 13, "sd": 15},
    ]
    
    for config in configs:
        try:
            print(f"Testing {config['name']}: SCK={config['sck']}, WS={config['ws']}, SD={config['sd']}")
            
            audio_out = I2S(
                0,
                sck=Pin(config['sck']),
                ws=Pin(config['ws']),
                sd=Pin(config['sd']),
                mode=I2S.TX,
                bits=16,
                format=I2S.MONO,
                rate=22050,
                ibuf=2048
            )
            
            # Generate a simple tone
            print("🔊 Playing test tone...")
            tone_data = bytearray()
            for i in range(22050):  # 1 second at 22050 Hz
                sample = int(16000 * math.sin(2 * math.pi * 440 * i / 22050))  # 440Hz tone
                tone_data.extend(sample.to_bytes(2, 'little', True))
            
            audio_out.write(tone_data)
            time.sleep(1.5)  # Wait for playback
            
            audio_out.deinit()
            print(f"✅ {config['name']} test complete")
            
            # Ask user if they heard anything
            print("*** DID YOU HEAR A BEEP? ***")
            time.sleep(2)
            
        except Exception as e:
            print(f"❌ {config['name']} failed: {e}")
    
    return True

def get_tts_audio():
    """Get TTS audio for testing"""
    print("\n=== GETTING TTS AUDIO ===")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": "Testing audio output on T-Watch S3"
    })
    
    try:
        print("🌐 Getting TTS audio...")
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ Got TTS audio: {len(audio_data)} bytes")
            return audio_data
        else:
            print(f"❌ TTS failed: {response.status_code}")
            return None
            
    except Exception as e:
        print(f"❌ TTS error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def test_tts_with_different_configs(tts_audio):
    """Test TTS audio with different I2S configurations"""
    if not tts_audio:
        print("❌ No TTS audio to test")
        return
    
    print("\n=== TTS AUDIO TEST ===")
    
    # Skip WAV header if present
    if tts_audio[:4] == b'RIFF':
        print("📄 Skipping WAV header")
        audio_data = tts_audio[44:]
    else:
        audio_data = tts_audio
    
    configs = [
        {"name": "High Volume Config", "sck": 41, "ws": 42, "sd": 2, "rate": 44100},
        {"name": "Alternative Config", "sck": 14, "ws": 15, "sd": 2, "rate": 22050},
    ]
    
    for config in configs:
        try:
            print(f"\nTesting {config['name']}...")
            
            audio_out = I2S(
                0,
                sck=Pin(config['sck']),
                ws=Pin(config['ws']),
                sd=Pin(config['sd']),
                mode=I2S.TX,
                bits=16,
                format=I2S.MONO,
                rate=config['rate'],
                ibuf=4096
            )
            
            # Amplify and play audio
            print("🔊 Playing TTS audio with maximum volume...")
            
            # Process audio in chunks with extreme amplification
            chunk_size = 1024
            for i in range(0, len(audio_data), chunk_size):
                chunk = audio_data[i:i+chunk_size]
                
                # Extreme amplification
                amplified_chunk = bytearray()
                for j in range(0, len(chunk), 2):
                    if j + 1 < len(chunk):
                        sample = int.from_bytes(chunk[j:j+2], 'little', True)
                        # Amplify by 8x with hard clipping
                        sample = max(-32767, min(32767, sample * 8))
                        amplified_chunk.extend(sample.to_bytes(2, 'little', True))
                
                audio_out.write(amplified_chunk)
                time.sleep_ms(5)
            
            # Wait for playback
            time.sleep(3)
            
            audio_out.deinit()
            print(f"✅ {config['name']} playback complete")
            print("*** DID YOU HEAR THE VOICE? ***")
            time.sleep(2)
            
        except Exception as e:
            print(f"❌ {config['name']} failed: {e}")

def main():
    print("=== T-WATCH S3 AUDIO DEBUG TEST ===")
    print("Testing different audio output methods")
    
    if not connect_wifi():
        return
    
    # Test 1: PWM beeps on different pins
    test_pwm_beep()
    
    # Test 2: I2S tone generation
    test_i2s_configurations()
    
    # Test 3: Get TTS audio
    tts_audio = get_tts_audio()
    
    # Test 4: Play TTS with different configs
    test_tts_with_different_configs(tts_audio)
    
    print("\n=== AUDIO TEST COMPLETE ===")
    print("If you heard any sounds, note which configuration worked!")

if __name__ == "__main__":
    main()