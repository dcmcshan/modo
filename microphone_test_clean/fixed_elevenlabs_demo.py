# Fixed ElevenLabs API Demo for MicroPython on T-Watch S3
# Issue: MicroPython urequests needs JSON as string, not dict

import network
import urequests as requests
import ujson as json
import time
import gc

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"  # Rachel voice

def connect_wifi():
    print("=== CONNECTING TO WIFI ===")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        print(f"Connecting to: {WIFI_SSID}")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        timeout = 20
        while not wlan.isconnected() and timeout > 0:
            print(f"Waiting for connection... ({timeout}s)")
            time.sleep(1)
            timeout -= 1
    
    if wlan.isconnected():
        print(f"✅ WiFi connected! IP: {wlan.ifconfig()[0]}")
        return True
    else:
        print("❌ WiFi connection failed!")
        return False

def test_minimal_tts():
    print("\n=== MINIMAL TTS TEST ===")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    # Start with absolute minimum required fields
    payload_dict = {
        "text": "Hello world"
    }
    
    # Convert to JSON string manually
    payload_json = json.dumps(payload_dict)
    
    print(f"🔗 URL: {url}")
    print(f"📤 JSON String: {payload_json}")
    
    try:
        print("🌐 Sending minimal TTS request...")
        # Send as string data, not json parameter
        response = requests.post(url, headers=headers, data=payload_json)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            audio_size = len(response.content)
            print(f"✅ MINIMAL TTS SUCCESS! Audio size: {audio_size} bytes")
            return True
        else:
            print(f"❌ TTS FAILED: {response.status_code}")
            try:
                error_text = response.text[:500]  # Limit error text
                print(f"Error: {error_text}")
            except:
                print("Could not read error response")
            return False
            
    except Exception as e:
        print(f"❌ Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def test_full_tts():
    print("\n=== FULL TTS TEST (All Required Fields) ===")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    # Include ALL required fields based on error message
    payload_dict = {
        "text": "Hello from MicroPython with all fields!",
        "model_id": "eleven_multilingual_v2",
        "language_code": None,
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.75,
            "style": 0.0,
            "use_speaker_boost": True
        },
        "pronunciation_dictionary_locators": None,
        "seed": None,
        "previous_text": None,
        "next_text": None,
        "previous_request_ids": None,
        "next_request_ids": None,
        "use_pvc_as_ivc": False,
        "apply_text_normalization": "auto",
        "apply_language_text_normalization": False
    }
    
    payload_json = json.dumps(payload_dict)
    
    print(f"🔗 URL: {url}")
    print(f"📤 Full JSON: {payload_json[:200]}...")
    
    try:
        print("🌐 Sending full TTS request...")
        response = requests.post(url, headers=headers, data=payload_json)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            audio_size = len(response.content)
            print(f"✅ FULL TTS SUCCESS! Audio size: {audio_size} bytes")
            return True
        else:
            print(f"❌ TTS FAILED: {response.status_code}")
            try:
                error_text = response.text[:300]
                print(f"Error: {error_text}")
            except:
                print("Could not read error response")
            return False
            
    except Exception as e:
        print(f"❌ Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def test_minimal_sfx():
    print("\n=== MINIMAL SFX TEST ===")
    
    url = "https://api.elevenlabs.io/v1/sound-generation"
    
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    # Minimal SFX payload
    payload_dict = {
        "text": "rain sounds",
        "duration_seconds": 3,
        "prompt_influence": 0.3
    }
    
    payload_json = json.dumps(payload_dict)
    
    print(f"🔗 URL: {url}")
    print(f"📤 JSON: {payload_json}")
    
    try:
        print("🌐 Sending SFX request...")
        response = requests.post(url, headers=headers, data=payload_json)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            print("✅ SFX SUCCESS!")
            return True
        else:
            print(f"❌ SFX FAILED: {response.status_code}")
            try:
                error_text = response.text[:300]
                print(f"Error: {error_text}")
            except:
                print("Could not read error response")
            return False
            
    except Exception as e:
        print(f"❌ Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def main():
    print("=== FIXED ELEVENLABS API DEMO ===")
    print("Testing JSON string payload format")
    print("Running on MicroPython T-Watch S3")
    
    if not connect_wifi():
        print("❌ Cannot continue without WiFi")
        return
    
    print("\n" + "="*50)
    print("Testing API calls...")
    
    # Test minimal first
    minimal_tts = test_minimal_tts()
    time.sleep(2)
    
    # Test full format if minimal works
    full_tts = False
    if minimal_tts:
        full_tts = test_full_tts()
        time.sleep(2)
    
    # Test SFX
    sfx_success = test_minimal_sfx()
    
    # Summary
    print("\n" + "="*50)
    print("=== RESULTS ===")
    print(f"Minimal TTS: {'✅ SUCCESS' if minimal_tts else '❌ FAILED'}")
    print(f"Full TTS:    {'✅ SUCCESS' if full_tts else '❌ FAILED'}")
    print(f"SFX:         {'✅ SUCCESS' if sfx_success else '❌ FAILED'}")
    
    if minimal_tts or full_tts:
        print("🎉 TTS IS WORKING!")
        print("The issue was JSON payload format in MicroPython")
    
    if sfx_success:
        print("🎵 SFX IS WORKING!")
    
    print("\n=== DEMO COMPLETE ===")

if __name__ == "__main__":
    main()