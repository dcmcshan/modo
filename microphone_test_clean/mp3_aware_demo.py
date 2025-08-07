# MP3-Aware TTS Demo for T-Watch S3 MicroPython
# Based on working Arduino example - handles MP3 format properly

import network
import urequests as requests
import ujson as json
import time
import gc
from machine import I2S, Pin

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

def get_elevenlabs_audio_properly():
    """Get ElevenLabs audio using the EXACT same method as working Arduino"""
    print("🌐 Getting ElevenLabs audio (Arduino method)...")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    
    # Use EXACT same headers as working Arduino example
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY,
        'Accept': 'audio/mpeg'  # Request MP3 format like Arduino
    }
    
    # Use EXACT same payload as working Arduino example
    payload = json.dumps({
        "text": "Hello! Testing clear audio with proper format.",
        "model_id": "eleven_monolingual_v1",  # Same model as Arduino
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.5
        }
    })
    
    print(f"🔗 URL: {url}")
    print(f"📤 Requesting MP3 format...")
    
    try:
        response = requests.post(url, headers=headers, data=payload)
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ Got audio: {len(audio_data)} bytes")
            
            # Check if it's MP3 format
            if len(audio_data) > 10:
                print("📄 Audio format analysis:")
                print(f"   First 4 bytes: {audio_data[:4]}")
                
                if audio_data[:3] == b'ID3':
                    print("   ✅ MP3 with ID3 header detected")
                elif audio_data[:2] == b'\xff\xfb' or audio_data[:2] == b'\xff\xfa':
                    print("   ✅ MP3 sync header detected")
                else:
                    print(f"   ⚠️  Unknown format: {audio_data[:4].hex()}")
            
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

def try_different_audio_formats(audio_data):
    """Try playing the audio data with different I2S configurations"""
    if not audio_data:
        return False
    
    print("🔊 Trying different I2S configurations...")
    
    # Configuration attempts based on common MP3 formats
    configs = [
        {"name": "MP3 22kHz Mono", "rate": 22050, "format": "MONO", "desc": "Common MP3 format"},
        {"name": "MP3 44kHz Mono", "rate": 44100, "format": "MONO", "desc": "CD quality mono"},
        {"name": "MP3 16kHz Mono", "rate": 16000, "format": "MONO", "desc": "Speech quality"},
        {"name": "MP3 48kHz Mono", "rate": 48000, "format": "MONO", "desc": "High quality"},
    ]
    
    for config in configs:
        print(f"\n📻 Testing: {config['name']} ({config['desc']})")
        
        try:
            # Setup I2S for this configuration
            i2s_format = I2S.MONO if config['format'] == 'MONO' else I2S.STEREO
            
            audio_out = I2S(
                0,
                sck=Pin(I2S_BCLK_PIN),
                ws=Pin(I2S_WCLK_PIN),
                sd=Pin(I2S_DOUT_PIN),
                mode=I2S.TX,
                bits=16,
                format=i2s_format,
                rate=config['rate'],
                ibuf=4096
            )
            
            print(f"   I2S: {config['rate']}Hz, {config['format']}")
            
            # Try to play the audio data
            # Since we can't decode MP3 in MicroPython, try playing raw data
            # and see if any configuration produces recognizable audio
            
            chunk_size = 1024
            chunks_played = 0
            max_chunks = 20  # Limit to avoid long static
            
            print("   🔊 Playing audio...")
            for i in range(0, min(len(audio_data), chunk_size * max_chunks), chunk_size):
                chunk = audio_data[i:i+chunk_size]
                
                # Minimal processing - just ensure even length
                if len(chunk) % 2 != 0:
                    chunk = chunk[:-1]
                
                audio_out.write(chunk)
                chunks_played += 1
                
                # Short delay between chunks
                time.sleep_ms(5)
            
            print(f"   Played {chunks_played} chunks")
            time.sleep(1)  # Wait a bit
            
            audio_out.deinit()
            
            print(f"   *** DID {config['name']} SOUND BETTER? ***")
            time.sleep(2)  # Give time to listen
            
        except Exception as e:
            print(f"   ❌ {config['name']} failed: {e}")
    
    return True

def main():
    print("=== MP3-AWARE TTS DEMO FOR T-WATCH S3 ===")
    print("Using Arduino example method for ElevenLabs audio")
    
    if not connect_wifi():
        return
    
    print("\n" + "="*50)
    
    # Get audio using Arduino method
    audio_data = get_elevenlabs_audio_properly()
    
    if audio_data:
        print(f"\n✅ Got {len(audio_data)} bytes of audio data")
        
        # Try different playback configurations
        try_different_audio_formats(audio_data)
        
        print("\n=== RESULTS ===")
        print("✅ ElevenLabs API working (same as Arduino)")
        print("⚠️  MP3 decoding needed for clear audio")
        print("💡 MicroPython needs MP3 decoder library")
        
    else:
        print("❌ Could not get audio data")
    
    print("\n=== ANALYSIS ===")
    print("🔍 The Arduino example works because:")
    print("   1. Requests MP3 format with Accept: audio/mpeg")
    print("   2. Uses MP3 decoder to convert to PCM")
    print("   3. Plays decoded PCM through I2S")
    print("   4. Uses instance.player which handles I2S config")
    print("\n💡 For MicroPython, we need:")
    print("   1. MP3 decoder library, OR")
    print("   2. Request WAV/PCM format from ElevenLabs")
    
    print("\n=== TEST COMPLETE ===")

if __name__ == "__main__":
    main()