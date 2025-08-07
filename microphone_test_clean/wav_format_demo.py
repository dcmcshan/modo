# WAV Format TTS Demo - Request PCM instead of MP3
# This should eliminate the static by getting decodable audio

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

def get_wav_audio_from_elevenlabs():
    """Request WAV/PCM format instead of MP3"""
    print("🌐 Requesting WAV format from ElevenLabs...")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    
    # Request WAV format instead of MP3
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY,
        'Accept': 'audio/wav'  # Request WAV instead of MP3!
    }
    
    payload = json.dumps({
        "text": "Hello! This should be clear audio in WAV format!",
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.7,
            "similarity_boost": 0.8
        }
    })
    
    print(f"🔗 URL: {url}")
    print(f"📤 Requesting WAV format...")
    
    try:
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ Got audio: {len(audio_data)} bytes")
            
            # Analyze format
            if len(audio_data) > 44:
                if audio_data[:4] == b'RIFF' and audio_data[8:12] == b'WAVE':
                    print("📄 ✅ WAV format confirmed!")
                    
                    # Extract WAV parameters
                    sample_rate = int.from_bytes(audio_data[24:28], 'little')
                    channels = int.from_bytes(audio_data[22:24], 'little')
                    bits_per_sample = int.from_bytes(audio_data[34:36], 'little')
                    
                    print(f"   Sample rate: {sample_rate}Hz")
                    print(f"   Channels: {channels}")
                    print(f"   Bits per sample: {bits_per_sample}")
                    
                    return audio_data, sample_rate, channels, bits_per_sample
                else:
                    print(f"📄 ❌ Not WAV format: {audio_data[:4]}")
                    return audio_data, None, None, None
            
            return audio_data, None, None, None
        else:
            print(f"❌ Request failed: {response.status_code}")
            print(f"Response: {response.text}")
            return None, None, None, None
            
    except Exception as e:
        print(f"❌ Error: {e}")
        return None, None, None, None
    finally:
        try:
            response.close()
        except:
            pass

def play_wav_audio(audio_data, sample_rate, channels, bits_per_sample):
    """Play WAV audio with correct I2S configuration"""
    if not audio_data:
        return False
    
    print("🔊 Playing WAV audio with correct configuration...")
    
    try:
        # Use the actual WAV parameters for I2S setup
        if sample_rate and channels:
            i2s_rate = sample_rate
            i2s_format = I2S.MONO if channels == 1 else I2S.STEREO
            print(f"   Using WAV params: {i2s_rate}Hz, {channels}ch")
        else:
            # Fallback to common settings
            i2s_rate = 22050
            i2s_format = I2S.MONO
            print("   Using fallback: 22050Hz, MONO")
        
        # Setup I2S with correct parameters
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=i2s_format,
            rate=i2s_rate,
            ibuf=4096
        )
        
        # Skip WAV header (44 bytes) if present
        if audio_data[:4] == b'RIFF':
            print("📄 Skipping WAV header...")
            pcm_data = audio_data[44:]
        else:
            pcm_data = audio_data
        
        print(f"🔊 Playing {len(pcm_data)} bytes of PCM data...")
        
        # Play audio in chunks with light amplification
        chunk_size = 1024
        total_chunks = len(pcm_data) // chunk_size
        
        for i in range(0, len(pcm_data), chunk_size):
            chunk = pcm_data[i:i+chunk_size]
            
            # Light amplification for volume
            if len(chunk) >= 2:
                amplified = bytearray()
                for j in range(0, len(chunk), 2):
                    if j + 1 < len(chunk):
                        sample = int.from_bytes(chunk[j:j+2], 'little', True)
                        # Light amplification to avoid distortion
                        sample = max(-32767, min(32767, sample * 3))
                        amplified.extend(sample.to_bytes(2, 'little', True))
                
                audio_out.write(amplified)
            else:
                audio_out.write(chunk)
            
            # Progress indicator
            if i % (chunk_size * 50) == 0:
                progress = (i // chunk_size) * 100 // total_chunks if total_chunks > 0 else 0
                print(f"   Progress: {progress}%")
            
            time.sleep_ms(2)
        
        # Wait for playback completion
        time.sleep(3)
        
        audio_out.deinit()
        print("✅ WAV playback complete")
        return True
        
    except Exception as e:
        print(f"❌ WAV playback failed: {e}")
        return False

def test_tone_first():
    """Test tone to confirm speaker works"""
    print("🔊 Testing tone first...")
    
    try:
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=22050,
            ibuf=2048
        )
        
        # Generate test tone
        tone_data = bytearray()
        for i in range(22050):  # 1 second
            sample = int(15000 * math.sin(2 * math.pi * 1000 * i / 22050))
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        audio_out.write(tone_data)
        time.sleep(1.5)
        audio_out.deinit()
        
        print("✅ Tone test complete")
        return True
        
    except Exception as e:
        print(f"❌ Tone test failed: {e}")
        return False

def main():
    print("=== WAV FORMAT TTS DEMO ===")
    print("Requesting WAV instead of MP3 to eliminate static")
    
    if not connect_wifi():
        return
    
    print("\n" + "="*50)
    
    # Test 1: Confirm speaker works
    print("1️⃣ Testing speaker with tone...")
    if not test_tone_first():
        print("❌ Speaker test failed")
        return
    
    print("✅ Speaker confirmed working")
    
    # Test 2: Get WAV audio from ElevenLabs
    print("\n2️⃣ Getting WAV audio from ElevenLabs...")
    audio_data, sample_rate, channels, bits = get_wav_audio_from_elevenlabs()
    
    if audio_data:
        print(f"✅ Got {len(audio_data)} bytes of audio")
        
        # Test 3: Play WAV audio
        print("\n3️⃣ Playing WAV audio...")
        success = play_wav_audio(audio_data, sample_rate, channels, bits)
        
        if success:
            print("\n*** DID YOU HEAR CLEAR SPEECH? ***")
        else:
            print("❌ WAV playback failed")
    else:
        print("❌ Could not get WAV audio")
    
    print("\n=== RESULTS ===")
    print("🔍 Key insight: Arduino works because it decodes MP3 to PCM")
    print("🎯 Solution: Request WAV format directly from ElevenLabs")
    print("✅ T-Watch S3 I2S speaker working with correct pins")
    
    print("\n=== TEST COMPLETE ===")

if __name__ == "__main__":
    main()