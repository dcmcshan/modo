# PCM Format TTS Demo - Request PCM instead of MP3 for clear audio
# Based on ElevenLabs PCM output format documentation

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

def get_pcm_audio_from_elevenlabs():
    """Request PCM format using output_format parameter"""
    print("🌐 Requesting PCM format from ElevenLabs...")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}?output_format=pcm_22050"
    
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload = json.dumps({
        "text": "Hello! This should be clear PCM audio instead of compressed MP3!",
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.7,
            "similarity_boost": 0.8
        }
    })
    
    print(f"🔗 URL: {url}")
    print(f"📤 Requesting PCM 22050Hz format...")
    
    try:
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ Got audio: {len(audio_data)} bytes")
            
            # Analyze format
            if len(audio_data) > 10:
                if audio_data[:4] == b'RIFF':
                    print("📄 WAV format detected (PCM wrapped in WAV)")
                elif audio_data[:3] == b'ID3':
                    print("📄 ❌ Still MP3 format (ID3 header)")
                else:
                    print("📄 ✅ Raw PCM format detected!")
                    print(f"   First 8 bytes: {audio_data[:8].hex()}")
            
            return audio_data
        else:
            print(f"❌ Request failed: {response.status_code}")
            print(f"Response: {response.text}")
            return None
            
    except Exception as e:
        print(f"❌ Error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def test_multiple_pcm_formats():
    """Test different PCM formats available"""
    print("🔊 Testing multiple PCM formats...")
    
    pcm_formats = [
        {"format": "pcm_16000", "rate": 16000, "desc": "16kHz PCM (speech quality)"},
        {"format": "pcm_22050", "rate": 22050, "desc": "22.05kHz PCM (good quality)"},
        {"format": "pcm_24000", "rate": 24000, "desc": "24kHz PCM (high quality)"},
    ]
    
    for pcm_config in pcm_formats:
        print(f"\n📻 Testing {pcm_config['desc']}")
        
        url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}?output_format={pcm_config['format']}"
        
        headers = {
            'Content-Type': 'application/json',
            'xi-api-key': ELEVENLABS_API_KEY
        }
        
        payload = json.dumps({
            "text": f"Testing {pcm_config['format']} format",
            "model_id": "eleven_multilingual_v2"
        })
        
        try:
            print(f"   🌐 Requesting {pcm_config['format']}...")
            response = requests.post(url, headers=headers, data=payload)
            
            if response.status_code == 200:
                audio_data = response.content
                print(f"   ✅ Got {len(audio_data)} bytes")
                
                # Test playback
                success = play_pcm_audio(audio_data, pcm_config['rate'])
                if success:
                    print(f"   *** DID {pcm_config['format']} SOUND CLEAR? ***")
                
            else:
                print(f"   ❌ Failed: {response.status_code}")
                print(f"   Response: {response.text}")
            
        except Exception as e:
            print(f"   ❌ Error: {e}")
        finally:
            try:
                response.close()
            except:
                pass
        
        time.sleep(2)  # Pause between tests

def play_pcm_audio(audio_data, sample_rate):
    """Play PCM audio with correct I2S configuration"""
    if not audio_data:
        return False
    
    print(f"🔊 Playing PCM audio at {sample_rate}Hz...")
    
    try:
        # Setup I2S with exact sample rate
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=sample_rate,  # Use exact PCM sample rate
            ibuf=4096
        )
        
        # PCM should be raw audio data, no header to skip
        print(f"🔊 Playing {len(audio_data)} bytes of raw PCM...")
        
        # Play in chunks with light amplification
        chunk_size = 1024
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            
            # Ensure even number of bytes for 16-bit samples
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            
            # Light amplification
            if len(chunk) >= 2:
                amplified = bytearray()
                for j in range(0, len(chunk), 2):
                    if j + 1 < len(chunk):
                        sample = int.from_bytes(chunk[j:j+2], 'little', True)
                        # Light amplification
                        sample = max(-32767, min(32767, sample * 4))
                        amplified.extend(sample.to_bytes(2, 'little', True))
                
                audio_out.write(amplified)
            else:
                audio_out.write(chunk)
            
            time.sleep_ms(1)
        
        # Wait for playback
        time.sleep(2)
        
        audio_out.deinit()
        print("✅ PCM playback complete")
        return True
        
    except Exception as e:
        print(f"❌ PCM playback failed: {e}")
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
    print("=== PCM FORMAT TTS DEMO ===")
    print("Using ElevenLabs PCM output format for clear audio")
    
    if not connect_wifi():
        return
    
    print("\n" + "="*50)
    
    # Test 1: Confirm speaker works
    print("1️⃣ Testing speaker with tone...")
    if not test_tone_first():
        print("❌ Speaker test failed")
        return
    
    print("✅ Speaker confirmed working")
    
    # Test 2: Test single PCM format
    print("\n2️⃣ Testing single PCM format...")
    audio_data = get_pcm_audio_from_elevenlabs()
    
    if audio_data:
        success = play_pcm_audio(audio_data, 22050)
        if success:
            print("\n*** DID YOU HEAR CLEAR SPEECH? ***")
            time.sleep(3)
    
    # Test 3: Test multiple PCM formats
    print("\n3️⃣ Testing multiple PCM formats...")
    test_multiple_pcm_formats()
    
    print("\n=== RESULTS ===")
    print("🎯 Key solution: Use output_format=pcm_XXXXX parameter")
    print("✅ T-Watch S3 I2S speaker working with pins 48,15,46")
    print("🔍 PCM format should eliminate MP3 decoding issues")
    
    print("\n=== TEST COMPLETE ===")

if __name__ == "__main__":
    main()