# Simple ElevenLabs API Test - Minimal Version
import network
import urequests as requests
import ujson as json
import time

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"

def connect_wifi():
    print("Connecting to WiFi...")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        while not wlan.isconnected():
            time.sleep(1)
    print(f"✅ WiFi connected! IP: {wlan.ifconfig()[0]}")
    return True

def test_simple_tts():
    print("\n=== SIMPLE TTS TEST ===")
    
    # Use the exact format from working Arduino examples
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    # Minimal payload
    payload = {
        "text": "Hello world"
    }
    
    print(f"URL: {url}")
    print(f"Payload: {json.dumps(payload)}")
    
    try:
        response = requests.post(url, headers=headers, json=payload)
        print(f"Response Code: {response.status_code}")
        
        if response.status_code == 200:
            print("✅ TTS SUCCESS!")
            print(f"Audio size: {len(response.content)} bytes")
            return True
        else:
            print(f"❌ TTS FAILED: {response.status_code}")
            print(f"Error: {response.text}")
            return False
            
    except Exception as e:
        print(f"❌ Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass

def main():
    print("=== SIMPLE ELEVENLABS API TEST ===")
    
    if not connect_wifi():
        return
        
    success = test_simple_tts()
    
    print(f"\n=== RESULT ===")
    print(f"TTS: {'✅ SUCCESS' if success else '❌ FAILED'}")
    
    if success:
        print("🎉 ElevenLabs TTS API is working!")
        print("The issue is with Arduino microphone, not the APIs")
    else:
        print("⚠️ API issue - check credentials or API changes")

if __name__ == "__main__":
    main()