import network
import urequests
import time
import machine
import json
import gc

# WiFi credentials
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"

# ElevenLabs API configuration
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"
ELEVENLABS_TTS_URL = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
ELEVENLABS_SFX_URL = "https://api.elevenlabs.io/v1/sound-generation"
ELEVENLABS_STT_URL = "https://api.elevenlabs.io/v1/speech-to-text"

# Audio configuration (T-Watch S3 pins)
I2S_BCLK = 48
I2S_WCLK = 15
I2S_DOUT = 46
I2S_DIN = 47   # Microphone data pin

def connect_wifi():
    print("=== WiFi Connection ===")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        print(f"Connecting to {WIFI_SSID}...")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        timeout = 15
        while not wlan.isconnected() and timeout > 0:
            print(".", end="")
            time.sleep(1)
            timeout -= 1
    
    if wlan.isconnected():
        print(f"\n✅ WiFi connected: {wlan.ifconfig()[0]}")
        return True
    else:
        print("\n❌ WiFi connection failed")
        return False

def generate_tts(text):
    """Generate TTS using clean PCM format"""
    print(f"🗣️ TTS: '{text}'")
    
    url = f"{ELEVENLABS_TTS_URL}?output_format=pcm_16000"
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": text,
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.8,
            "similarity_boost": 0.7
        }
    }
    
    try:
        response = urequests.post(url, headers=headers, data=json.dumps(payload))
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ TTS: {len(audio_data)} bytes")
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

def generate_sfx(prompt):
    """Generate SFX using clean PCM format"""
    print(f"🎵 SFX: '{prompt}'")
    
    url = f"{ELEVENLABS_SFX_URL}?output_format=pcm_16000"
    headers = {
        "xi-api-key": ELEVENLABS_API_KEY,
        "Content-Type": "application/json"
    }
    
    payload = {
        "text": prompt,
        "duration_seconds": 3,
        "prompt_influence": 0.3
    }
    
    try:
        response = urequests.post(url, headers=headers, data=json.dumps(payload))
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ SFX: {len(audio_data)} bytes")
            return audio_data
        else:
            print(f"❌ SFX failed: {response.status_code}")
            return None
    except Exception as e:
        print(f"❌ SFX error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def play_audio(audio_data):
    """Play PCM audio cleanly"""
    if not audio_data:
        return False
    
    try:
        # Setup I2S for playback
        i2s_out = machine.I2S(0,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play in chunks
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        # Wait for playback to finish
        time.sleep(1)
        i2s_out.deinit()
        return True
        
    except Exception as e:
        print(f"❌ Playback error: {e}")
        return False

def record_audio(duration_seconds=3):
    """Record audio from microphone for STT"""
    print(f"🎤 Recording for {duration_seconds} seconds...")
    
    try:
        # Setup I2S for recording
        i2s_in = machine.I2S(1,
                            sck=machine.Pin(I2S_BCLK),
                            ws=machine.Pin(I2S_WCLK),
                            sd=machine.Pin(I2S_DIN),
                            mode=machine.I2S.RX,
                            bits=16,
                            format=machine.I2S.MONO,
                            rate=16000,
                            ibuf=4096)
        
        # Record audio
        samples_needed = 16000 * duration_seconds * 2  # 16-bit samples
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        start_time = time.ticks_ms()
        while bytes_recorded < samples_needed:
            chunk = bytearray(1024)
            bytes_read = i2s_in.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
            
            # Timeout check
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 2) * 1000:
                break
        
        i2s_in.deinit()
        
        print(f"✅ Recorded {bytes_recorded} bytes")
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording error: {e}")
        return None

def transcribe_audio(audio_data):
    """Transcribe audio using ElevenLabs STT"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        # Create multipart form data
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        
        # Build multipart body
        body = bytearray()
        
        # Add audio file part
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="audio"; filename="audio.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(audio_data)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        if response.status_code == 200:
            result = json.loads(response.text)
            text = result.get('text', '').strip()
            print(f"✅ STT: '{text}'")
            return text
        else:
            print(f"❌ STT failed: {response.status_code}")
            print(f"Response: {response.text}")
            return None
            
    except Exception as e:
        print(f"❌ STT error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def main_demo():
    """Main demo with TTS, SFX, and STT feedback loop"""
    print("=== TTS + SFX + STT Feedback Demo ===")
    
    if not connect_wifi():
        return
    
    # Demo sequence
    sfx_prompts = [
        "gentle bell chime",
        "ocean waves",
        "bird singing",
        "rain on leaves",
        "crackling fire"
    ]
    
    print("\n🎬 Starting audio feedback demo...")
    
    for i, sfx_prompt in enumerate(sfx_prompts):
        print(f"\n--- Round {i+1}: {sfx_prompt} ---")
        
        # Step 1: Announce what SFX we're about to play
        announcement = f"Now playing sound effect: {sfx_prompt}"
        tts_audio = generate_tts(announcement)
        
        if tts_audio:
            print("🔊 Playing TTS announcement...")
            play_audio(tts_audio)
            time.sleep(1)
        
        # Step 2: Generate and play the SFX
        sfx_audio = generate_sfx(sfx_prompt)
        if sfx_audio:
            print("🔊 Playing SFX...")
            play_audio(sfx_audio)
            time.sleep(1)
        
        # Step 3: Record what we just played (STT feedback)
        print("🎤 Now listening to what we just played...")
        time.sleep(0.5)  # Brief pause
        
        recorded_audio = record_audio(duration_seconds=4)
        if recorded_audio:
            # Try to transcribe what we heard
            transcribed_text = transcribe_audio(recorded_audio)
            
            if transcribed_text:
                # Step 4: Respond to what we heard
                response = f"I heard: {transcribed_text}. That was the {sfx_prompt} sound effect."
                response_audio = generate_tts(response)
                
                if response_audio:
                    print("🔊 Playing feedback response...")
                    play_audio(response_audio)
        
        print(f"✅ Round {i+1} complete")
        time.sleep(2)  # Pause between rounds
        
        # Memory cleanup
        gc.collect()
    
    print("\n🎉 Demo complete!")
    print("This demo showed:")
    print("1. TTS announcing SFX prompts")
    print("2. SFX generation and playback") 
    print("3. STT listening to the audio output")
    print("4. Feedback loop with TTS responses")

if __name__ == "__main__":
    main_demo()


