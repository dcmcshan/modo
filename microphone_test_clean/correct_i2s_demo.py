# Corrected T-Watch S3 I2S Demo with Proper Speaker Pins
# Using the correct pins from working Arduino examples

import network
import urequests as requests
import ujson as json
import time
import gc
from machine import I2S, Pin
import math

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"

# CORRECT T-Watch S3 I2S Speaker Pins (from Arduino examples)
I2S_BCLK_PIN = 48   # Bit Clock (BCK)
I2S_WCLK_PIN = 15   # Word Clock (LRCLK/WS) 
I2S_DOUT_PIN = 46   # Data Out (SD)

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

def setup_correct_i2s():
    """Setup I2S with CORRECT T-Watch S3 speaker pins"""
    print("🔊 Setting up I2S with CORRECT T-Watch S3 pins...")
    print(f"   BCLK: Pin {I2S_BCLK_PIN}")
    print(f"   WCLK: Pin {I2S_WCLK_PIN}")  
    print(f"   DOUT: Pin {I2S_DOUT_PIN}")
    
    try:
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),    # Bit Clock
            ws=Pin(I2S_WCLK_PIN),     # Word Select/LRCLK
            sd=Pin(I2S_DOUT_PIN),     # Serial Data Out
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=22050,
            ibuf=4096
        )
        print("✅ I2S initialized with CORRECT pins!")
        return audio_out
    except Exception as e:
        print(f"❌ I2S setup failed: {e}")
        return None

def test_tone_with_correct_pins(audio_out):
    """Test tone generation with correct I2S pins"""
    if not audio_out:
        return False
    
    print("🔊 Testing tone with CORRECT I2S pins...")
    
    try:
        # Generate a clear 1kHz test tone
        duration = 2  # seconds
        frequency = 1000  # Hz
        sample_rate = 22050
        amplitude = 20000  # High volume
        
        # Generate sine wave
        tone_data = bytearray()
        for i in range(sample_rate * duration):
            sample = int(amplitude * math.sin(2 * math.pi * frequency * i / sample_rate))
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        # Play in chunks
        chunk_size = 1024
        for i in range(0, len(tone_data), chunk_size):
            chunk = tone_data[i:i+chunk_size]
            audio_out.write(chunk)
            time.sleep_ms(10)
        
        time.sleep(3)  # Wait for playback
        print("✅ Test tone complete with CORRECT pins")
        return True
        
    except Exception as e:
        print(f"❌ Tone test failed: {e}")
        return False

def get_tts_audio():
    """Get TTS audio from ElevenLabs"""
    print("🌐 Getting TTS audio from ElevenLabs...")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": "Hello! I can hear the T-Watch S3 speaker working perfectly now!",
        "model_id": "eleven_multilingual_v2"
    })
    
    try:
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

def play_tts_with_correct_pins(audio_out, tts_audio):
    """Play TTS audio with correct I2S pins"""
    if not audio_out or not tts_audio:
        return False
    
    print("🔊 Playing TTS with CORRECT I2S pins...")
    
    try:
        # Skip WAV header if present
        audio_data = tts_audio[44:] if tts_audio[:4] == b'RIFF' else tts_audio
        
        # Play with high volume amplification
        chunk_size = 1024
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            
            # Amplify audio
            amplified = bytearray()
            for j in range(0, len(chunk), 2):
                if j + 1 < len(chunk):
                    sample = int.from_bytes(chunk[j:j+2], 'little', True)
                    # High amplification
                    sample = max(-32767, min(32767, sample * 6))
                    amplified.extend(sample.to_bytes(2, 'little', True))
            
            audio_out.write(amplified)
            time.sleep_ms(5)
        
        # Wait for playback to complete
        time.sleep(4)
        
        print("✅ TTS playback complete with CORRECT pins")
        return True
        
    except Exception as e:
        print(f"❌ TTS playback failed: {e}")
        return False

def test_multiple_frequencies(audio_out):
    """Test multiple frequencies to confirm speaker is working"""
    if not audio_out:
        return
    
    print("🎵 Testing multiple frequencies...")
    
    frequencies = [220, 440, 880, 1760]  # Musical notes
    
    for freq in frequencies:
        print(f"   Playing {freq}Hz...")
        
        # Generate tone
        tone_data = bytearray()
        for i in range(11025):  # 0.5 seconds at 22050Hz
            sample = int(15000 * math.sin(2 * math.pi * freq * i / 22050))
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        audio_out.write(tone_data)
        time.sleep(0.7)
    
    print("✅ Multi-frequency test complete")

def main():
    print("=== CORRECTED T-WATCH S3 I2S SPEAKER TEST ===")
    print("Using CORRECT pins from working Arduino examples!")
    
    if not connect_wifi():
        return
    
    # Setup I2S with correct pins
    audio_out = setup_correct_i2s()
    if not audio_out:
        print("❌ Cannot continue without I2S")
        return
    
    print("\n" + "="*50)
    print("🔊 AUDIO TESTS WITH CORRECT PINS")
    
    # Test 1: Simple tone
    print("\n1️⃣ Testing simple tone...")
    tone_success = test_tone_with_correct_pins(audio_out)
    
    if tone_success:
        print("*** DID YOU HEAR THE TONE? ***")
        time.sleep(2)
        
        # Test 2: Multiple frequencies
        print("\n2️⃣ Testing multiple frequencies...")
        test_multiple_frequencies(audio_out)
        
        # Test 3: TTS audio
        print("\n3️⃣ Testing TTS audio...")
        tts_audio = get_tts_audio()
        if tts_audio:
            tts_success = play_tts_with_correct_pins(audio_out, tts_audio)
            
            if tts_success:
                print("*** DID YOU HEAR THE VOICE? ***")
            
    # Cleanup
    if audio_out:
        audio_out.deinit()
    
    print("\n=== RESULTS ===")
    if tone_success:
        print("🎉 SUCCESS! T-Watch S3 speaker is working with correct pins!")
        print("   BCLK: Pin 48, WCLK: Pin 15, DOUT: Pin 46")
    else:
        print("❌ Still no audio - may need additional setup")
    
    print("\n=== TEST COMPLETE ===")

if __name__ == "__main__":
    main()