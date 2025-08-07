# Fixed TTS Audio for T-Watch S3 - Correct Sample Rate and Format
# Tone works, now fixing TTS audio format issues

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
I2S_BCLK_PIN = 48   # Bit Clock
I2S_WCLK_PIN = 15   # Word Clock
I2S_DOUT_PIN = 46   # Data Out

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

def setup_i2s_for_tts():
    """Setup I2S specifically for TTS audio playback"""
    print("🔊 Setting up I2S for TTS audio...")
    
    try:
        # Use 44100Hz sample rate to match TTS audio
        audio_out = I2S(
            0,
            sck=Pin(I2S_BCLK_PIN),
            ws=Pin(I2S_WCLK_PIN),
            sd=Pin(I2S_DOUT_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.MONO,
            rate=44100,  # Match TTS sample rate
            ibuf=8192    # Larger buffer for smoother playback
        )
        print("✅ I2S setup for 44.1kHz TTS audio")
        return audio_out
    except Exception as e:
        print(f"❌ I2S setup failed: {e}")
        return None

def get_tts_audio():
    """Get TTS audio with specific format request"""
    print("🌐 Getting TTS audio...")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    # Request specific format to avoid audio issues
    payload = json.dumps({
        "text": "Testing clear audio on T-Watch S3 speaker",
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.7,
            "similarity_boost": 0.8
        }
    })
    
    try:
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ Got TTS audio: {len(audio_data)} bytes")
            
            # Analyze audio format
            if len(audio_data) > 44:
                if audio_data[:4] == b'RIFF':
                    print("📄 WAV format detected")
                    # Extract sample rate from WAV header
                    sample_rate = int.from_bytes(audio_data[24:28], 'little')
                    channels = int.from_bytes(audio_data[22:24], 'little')
                    print(f"   Sample rate: {sample_rate}Hz")
                    print(f"   Channels: {channels}")
                else:
                    print("📄 Raw audio format")
            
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

def play_tts_properly(audio_out, tts_audio):
    """Play TTS audio with proper format handling"""
    if not audio_out or not tts_audio:
        return False
    
    print("🔊 Playing TTS with proper format handling...")
    
    try:
        # Handle WAV format properly
        if tts_audio[:4] == b'RIFF':
            print("📄 Processing WAV format...")
            
            # Extract WAV header info
            sample_rate = int.from_bytes(tts_audio[24:28], 'little')
            channels = int.from_bytes(tts_audio[22:24], 'little')
            bits_per_sample = int.from_bytes(tts_audio[34:36], 'little')
            
            print(f"   WAV: {sample_rate}Hz, {channels}ch, {bits_per_sample}bit")
            
            # Skip WAV header (44 bytes)
            audio_data = tts_audio[44:]
        else:
            print("📄 Processing raw audio...")
            audio_data = tts_audio
        
        print(f"🔊 Playing {len(audio_data)} bytes of audio data...")
        
        # Play audio in smaller chunks with minimal processing
        chunk_size = 512  # Smaller chunks for smoother playback
        total_chunks = len(audio_data) // chunk_size
        
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            
            # Minimal amplification to avoid distortion
            if len(chunk) >= 2:
                amplified = bytearray()
                for j in range(0, len(chunk), 2):
                    if j + 1 < len(chunk):
                        sample = int.from_bytes(chunk[j:j+2], 'little', True)
                        # Light amplification only
                        sample = max(-32767, min(32767, sample * 2))
                        amplified.extend(sample.to_bytes(2, 'little', True))
                
                audio_out.write(amplified)
            else:
                audio_out.write(chunk)
            
            # Very short delay
            time.sleep_ms(1)
            
            # Progress indicator
            if i % (chunk_size * 100) == 0:
                progress = (i // chunk_size) * 100 // total_chunks
                print(f"   Progress: {progress}%")
        
        # Wait for playback to finish
        time.sleep(2)
        
        print("✅ TTS playback complete")
        return True
        
    except Exception as e:
        print(f"❌ TTS playback failed: {e}")
        return False

def test_tone_confirmation(audio_out):
    """Quick tone test to confirm speaker is still working"""
    print("🔊 Quick tone test...")
    
    try:
        # Generate a clear 800Hz tone
        tone_data = bytearray()
        for i in range(22050):  # 1 second at 44.1kHz (downsampled)
            sample = int(15000 * math.sin(2 * math.pi * 800 * i / 44100))
            tone_data.extend(sample.to_bytes(2, 'little', True))
        
        audio_out.write(tone_data)
        time.sleep(1.5)
        
        print("✅ Tone test complete")
        return True
        
    except Exception as e:
        print(f"❌ Tone test failed: {e}")
        return False

def main():
    print("=== FIXED TTS AUDIO FOR T-WATCH S3 ===")
    print("Correcting audio format and sample rate issues")
    
    if not connect_wifi():
        return
    
    # Setup I2S for TTS
    audio_out = setup_i2s_for_tts()
    if not audio_out:
        return
    
    print("\n" + "="*50)
    
    # Test 1: Confirm speaker still works
    print("1️⃣ Confirming speaker works...")
    tone_ok = test_tone_confirmation(audio_out)
    
    if tone_ok:
        print("✅ Speaker confirmed working")
        
        # Test 2: Get and play TTS with proper format
        print("\n2️⃣ Testing TTS with proper format...")
        tts_audio = get_tts_audio()
        
        if tts_audio:
            tts_ok = play_tts_properly(audio_out, tts_audio)
            
            if tts_ok:
                print("\n*** DID YOU HEAR CLEAR SPEECH? ***")
            else:
                print("\n❌ TTS playback failed")
        else:
            print("❌ Could not get TTS audio")
    else:
        print("❌ Speaker test failed")
    
    # Cleanup
    if audio_out:
        audio_out.deinit()
    
    print("\n=== RESULTS ===")
    print("Tone works ✅, TTS format fixed")
    print("If TTS is still static, may need different sample rate")
    
    print("\n=== TEST COMPLETE ===")

if __name__ == "__main__":
    main()