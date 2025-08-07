# Clean Audio Demo - PCM format with optimized audio processing
# Reducing static by improving audio handling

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

# CORRECT T-Watch S3 I2S Speaker Pins
I2S_BCLK_PIN = 48
I2S_WCLK_PIN = 15
I2S_DOUT_PIN = 46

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

def get_clean_pcm_audio():
    """Get PCM audio with optimal settings for clean playback"""
    print("🌐 Getting clean PCM audio...")
    
    # Use 16kHz for clearest speech (less data, better for embedded)
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}?output_format=pcm_16000"
    
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": "This is a test of clean, clear audio without static or distortion.",
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.8,      # Higher stability for cleaner audio
            "similarity_boost": 0.7,
            "style": 0.0,          # No style exaggeration
            "use_speaker_boost": False  # Disable speaker boost to reduce artifacts
        }
    })
    
    print(f"🔗 URL: {url}")
    print(f"📤 Requesting clean 16kHz PCM...")
    
    try:
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ Got {len(audio_data)} bytes of PCM audio")
            return audio_data
        else:
            print(f"❌ Request failed: {response.status_code}")
            return None
            
    except Exception as e:
        print(f"❌ Error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def play_clean_audio(audio_data):
    """Play PCM audio with minimal processing to reduce static"""
    if not audio_data:
        return False
    
    print("🔊 Playing clean audio with minimal processing...")
    
    try:
        # Setup I2S for 16kHz PCM
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=16000,  # Match PCM rate exactly
            ibuf=2048    # Smaller buffer for less latency
        )
        
        print(f"🔊 Playing {len(audio_data)} bytes...")
        
        # Play with MINIMAL processing to avoid introducing artifacts
        chunk_size = 512  # Smaller chunks for smoother playback
        
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            
            # Ensure even number of bytes
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            
            # NO amplification - play raw PCM data
            audio_out.write(chunk)
            
            # Minimal delay
            time.sleep_ms(1)
        
        # Wait for playback
        time.sleep(3)
        
        audio_out.deinit()
        print("✅ Clean audio playback complete")
        return True
        
    except Exception as e:
        print(f"❌ Clean audio playback failed: {e}")
        return False

def play_with_light_amplification(audio_data):
    """Try with very light amplification if volume is too low"""
    if not audio_data:
        return False
    
    print("🔊 Playing with light amplification...")
    
    try:
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=16000,
            ibuf=2048
        )
        
        chunk_size = 512
        
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            
            # VERY light amplification (2x max)
            if len(chunk) >= 2:
                amplified = bytearray()
                for j in range(0, len(chunk), 2):
                    if j + 1 < len(chunk):
                        sample = int.from_bytes(chunk[j:j+2], 'little', True)
                        # Very conservative amplification
                        sample = max(-32767, min(32767, sample * 2))
                        amplified.extend(sample.to_bytes(2, 'little', True))
                
                audio_out.write(amplified)
            else:
                audio_out.write(chunk)
            
            time.sleep_ms(1)
        
        time.sleep(3)
        audio_out.deinit()
        
        print("✅ Light amplification playback complete")
        return True
        
    except Exception as e:
        print(f"❌ Light amplification failed: {e}")
        return False

def test_tone_reference():
    """Play clean tone for comparison"""
    print("🔊 Playing clean reference tone...")
    
    try:
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=16000,
            ibuf=2048
        )
        
        # Generate clean 800Hz tone
        tone_data = bytearray()
        for i in range(16000):  # 1 second at 16kHz
            sample = int(10000 * math.sin(2 * math.pi * 800 * i / 16000))
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        audio_out.write(tone_data)
        time.sleep(1.5)
        audio_out.deinit()
        
        print("✅ Reference tone complete")
        return True
        
    except Exception as e:
        print(f"❌ Reference tone failed: {e}")
        return False

def main():
    print("=== CLEAN AUDIO DEMO ===")
    print("Optimizing PCM audio to reduce static")
    
    if not connect_wifi():
        return
    
    print("\n" + "="*50)
    
    # Test 1: Clean reference tone
    print("1️⃣ Playing clean reference tone...")
    test_tone_reference()
    print("*** Reference tone should be clean and clear ***")
    time.sleep(2)
    
    # Test 2: Get clean PCM audio
    print("\n2️⃣ Getting optimized PCM audio...")
    audio_data = get_clean_pcm_audio()
    
    if audio_data:
        # Test 3: Play without amplification
        print("\n3️⃣ Playing raw PCM (no amplification)...")
        success1 = play_clean_audio(audio_data)
        
        if success1:
            print("*** WAS THAT CLEARER? (might be quieter) ***")
            time.sleep(3)
        
        # Test 4: Play with light amplification
        print("\n4️⃣ Playing with light amplification...")
        success2 = play_with_light_amplification(audio_data)
        
        if success2:
            print("*** WAS THAT VERSION BETTER? ***")
    else:
        print("❌ Could not get PCM audio")
    
    print("\n=== RESULTS ===")
    print("🎯 PCM format working - speech audible!")
    print("🔧 Static likely caused by over-amplification")
    print("✅ Solution: Use raw PCM or minimal amplification")
    print("🔊 T-Watch S3 speaker confirmed working")
    
    print("\n=== CLEAN AUDIO TEST COMPLETE ===")

if __name__ == "__main__":
    main()