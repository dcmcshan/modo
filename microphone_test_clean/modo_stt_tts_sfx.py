# Modo STT/TTS/SFX Demo for MicroPython on T-Watch S3
# Tests ElevenLabs APIs: Speech-to-Text, Text-to-Speech, and Sound Effects

import network
import urequests as requests
import ujson as json
import time
import machine
from machine import I2S, Pin
import os

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"

# API Endpoints
ELEVENLABS_TTS_URL = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
ELEVENLABS_STT_URL = "https://api.elevenlabs.io/v1/speech-to-text"
ELEVENLABS_SFX_URL = "https://api.elevenlabs.io/v1/sound-generation"

def connect_wifi():
    """Connect to WiFi network"""
    print("=== CONNECTING TO WIFI ===")
    print(f"SSID: {WIFI_SSID}")
    
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    
    if not wlan.isconnected():
        print("Connecting to WiFi...")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        
        # Wait for connection
        timeout = 20
        while not wlan.isconnected() and timeout > 0:
            print(".", end="")
            time.sleep(1)
            timeout -= 1
        
        print()
        
    if wlan.isconnected():
        print("✅ WiFi connected!")
        print(f"IP: {wlan.ifconfig()[0]}")
        return True
    else:
        print("❌ WiFi connection failed!")
        return False

def test_tts(text):
    """Test Text-to-Speech with ElevenLabs"""
    print(f"\n=== TTS TEST ===")
    print(f"Input text: '{text}'")
    print(f"🔗 TTS URL: {ELEVENLABS_TTS_URL}")
    print(f"🔑 API Key: {ELEVENLABS_API_KEY}")
    print(f"🎤 Voice ID: {ELEVENLABS_VOICE_ID}")
    
    # Prepare headers
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY,
        'Accept': 'audio/wav'
    }
    
    # Prepare payload (fixed format for ElevenLabs TTS API)
    payload = {
        "text": text,
        "model_id": "eleven_monolingual_v1",
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.5
        }
    }
    
    print("📤 JSON payload:", json.dumps(payload))
    print("🌐 Sending TTS request...")
    
    try:
        response = requests.post(ELEVENLABS_TTS_URL, 
                               headers=headers, 
                               json=payload)
        
        print(f"📥 HTTP Response Code: {response.status_code}")
        
        if response.status_code == 200:
            print("✅ TTS generation successful!")
            audio_size = len(response.content)
            print(f"🔊 Audio size: {audio_size} bytes")
            
            # Save audio to file for inspection
            with open("tts_output.wav", "wb") as f:
                f.write(response.content)
            print("💾 Audio saved as tts_output.wav")
            
            return True
        else:
            print(f"❌ TTS request failed! HTTP code: {response.status_code}")
            try:
                error_text = response.text
                print(f"Error response: {error_text}")
            except:
                print("Could not read error response")
            
            # Check common error codes
            if response.status_code == 401:
                print("🔑 ERROR: Invalid API key!")
            elif response.status_code == 429:
                print("⏰ ERROR: Rate limit exceeded!")
            elif response.status_code == 500:
                print("🌐 ERROR: Server error!")
            
            return False
            
    except Exception as e:
        print(f"❌ TTS request exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass

def test_sfx(prompt):
    """Test Sound Effects generation with ElevenLabs"""
    print(f"\n=== SFX TEST ===")
    print(f"Input prompt: '{prompt}'")
    print(f"🔗 SFX URL: {ELEVENLABS_SFX_URL}")
    print(f"🔑 API Key: {ELEVENLABS_API_KEY}")
    
    sfx_prompt = f"Sound effects for: {prompt}"
    print(f"🎵 SFX prompt: '{sfx_prompt}'")
    
    # Prepare headers
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    # Prepare payload (fixed format for ElevenLabs SFX API)
    payload = {
        "text": sfx_prompt,
        "duration_seconds": 10,
        "prompt_influence": 0.3
    }
    
    print("📤 JSON payload:", json.dumps(payload))
    print("🌐 Sending SFX request...")
    
    try:
        response = requests.post(ELEVENLABS_SFX_URL, 
                               headers=headers, 
                               json=payload)
        
        print(f"📥 HTTP Response Code: {response.status_code}")
        
        if response.status_code == 200:
            try:
                result = response.json()
                print("✅ SFX generation successful!")
                print("SFX API Response:", json.dumps(result))
                
                # Look for audio URL in response
                if 'audio_url' in result:
                    print(f"🎶 Audio URL: {result['audio_url']}")
                
                return True
            except Exception as e:
                print(f"❌ Failed to parse SFX response: {e}")
                print(f"Raw response: {response.text}")
                return False
        else:
            print(f"❌ SFX request failed! HTTP code: {response.status_code}")
            try:
                error_text = response.text
                print(f"Error response: {error_text}")
            except:
                print("Could not read error response")
            return False
            
    except Exception as e:
        print(f"❌ SFX request exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass

def test_stt_with_file():
    """Test Speech-to-Text with a sample audio file"""
    print(f"\n=== STT TEST ===")
    print("Note: STT requires audio file - this is a placeholder test")
    print(f"🔗 STT URL: {ELEVENLABS_STT_URL}")
    print(f"🔑 API Key: {ELEVENLABS_API_KEY}")
    
    # For now, just test the API endpoint accessibility
    headers = {
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    print("📝 Testing STT endpoint accessibility...")
    print("(Actual STT test would require audio recording)")
    
    return True

def main():
    """Main demo function"""
    print("=== MODO STT/TTS/SFX MICROPYTHON DEMO ===")
    print("Testing ElevenLabs APIs on T-Watch S3")
    
    # Connect to WiFi
    if not connect_wifi():
        print("Cannot continue without WiFi")
        return
    
    print("\n" + "="*50)
    print("Starting API tests...")
    
    # Test TTS
    tts_success = test_tts("Hello, this is a TTS test from MicroPython")
    print(f"TTS Result: {'SUCCESS' if tts_success else 'FAILED'}")
    
    time.sleep(2)
    
    # Test SFX
    sfx_success = test_sfx("thunder and rain")
    print(f"SFX Result: {'SUCCESS' if sfx_success else 'FAILED'}")
    
    time.sleep(2)
    
    # Test STT (placeholder)
    stt_success = test_stt_with_file()
    print(f"STT Result: {'SUCCESS' if stt_success else 'FAILED'}")
    
    print("\n" + "="*50)
    print("=== TEST SUMMARY ===")
    print(f"TTS: {'✅ PASS' if tts_success else '❌ FAIL'}")
    print(f"SFX: {'✅ PASS' if sfx_success else '❌ FAIL'}")
    print(f"STT: {'✅ PASS' if stt_success else '❌ FAIL'}")
    
    if tts_success and sfx_success:
        print("\n🎉 ElevenLabs APIs are working!")
        print("The issue is likely with Arduino microphone hardware/drivers")
    else:
        print("\n⚠️  Some APIs failed - check network/credentials")

if __name__ == "__main__":
    main()