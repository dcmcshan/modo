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
    """Generate car noise SFX using clean PCM format"""
    print(f"🚗 SFX: '{prompt}'")
    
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

def amplify_audio(audio_data, gain=3.0):
    """Amplify audio with overflow protection"""
    if not audio_data or len(audio_data) < 2:
        return audio_data
    
    print(f"🔊 Amplifying audio by {gain}x...")
    amplified = bytearray()
    
    for i in range(0, len(audio_data), 2):
        if i + 1 < len(audio_data):
            # Convert to 16-bit signed integer
            sample = int.from_bytes(audio_data[i:i+2], 'little', True)
            
            # Amplify with overflow protection
            amplified_sample = int(sample * gain)
            amplified_sample = max(-32767, min(32767, amplified_sample))
            
            # Convert back to bytes
            amplified.extend(amplified_sample.to_bytes(2, 'little', True))
    
    return bytes(amplified)

def play_audio_loud(audio_data):
    """Play PCM audio with amplification for louder volume"""
    if not audio_data:
        return False
    
    try:
        # Amplify the audio for louder playback
        loud_audio = amplify_audio(audio_data, gain=4.0)  # 4x amplification
        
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
        for i in range(0, len(loud_audio), chunk_size):
            chunk = loud_audio[i:i+chunk_size]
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

def record_audio(duration_seconds=4):
    """Record audio from microphone"""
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

def transcribe_audio_fixed(audio_data):
    """Transcribe audio using corrected ElevenLabs STT parameters"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        # Create multipart form data with correct field names
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        
        # Build multipart body
        body = bytearray()
        
        # Add the audio file with correct field name "file" (not "audio")
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="recording.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(audio_data)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        print(f"📤 Sending STT request with {len(body)} bytes...")
        
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        print(f"📥 STT Response: {response.status_code}")
        
        if response.status_code == 200:
            result = json.loads(response.text)
            text = result.get('text', '').strip()
            print(f"✅ STT Result: '{text}'")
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

def car_demo_loud():
    """Car noise demo with louder audio and fixed STT"""
    print("=== LOUD Car Noise Demo (Fixed STT) ===")
    
    if not connect_wifi():
        return
    
    # Car-related sound effects
    car_sounds = [
        "car engine revving",
        "car horn beeping", 
        "motorcycle engine"
    ]
    
    print("\n🚗 Starting loud car demo...")
    
    for i, car_sound in enumerate(car_sounds):
        print(f"\n--- Round {i+1}: {car_sound} ---")
        
        # Step 1: Generate and play TTS announcement (LOUD)
        announcement = f"Now playing: {car_sound}"
        tts_audio = generate_tts(announcement)
        
        if tts_audio:
            print("🔊 Playing LOUD TTS announcement...")
            play_audio_loud(tts_audio)
            time.sleep(1)
        
        # Step 2: Generate and play SFX (LOUD)
        sfx_audio = generate_sfx(car_sound)
        if sfx_audio:
            print("🔊 Playing LOUD car SFX...")
            play_audio_loud(sfx_audio)
            time.sleep(1)
        
        # Step 3: Record some audio
        print("🎤 Recording ambient audio...")
        recorded_audio = record_audio(duration_seconds=3)
        
        if recorded_audio:
            # Step 4: Try STT with fixed parameters
            transcribed_text = transcribe_audio_fixed(recorded_audio)
            
            if transcribed_text:
                # Step 5: Respond to what we heard
                response = f"I detected: {transcribed_text}"
                response_audio = generate_tts(response)
                
                if response_audio:
                    print("🔊 Playing LOUD response...")
                    play_audio_loud(response_audio)
        
        print(f"✅ Round {i+1} complete")
        time.sleep(2)
        
        # Memory cleanup
        gc.collect()
    
    print("\n🎉 Loud car demo complete!")
    print("🔊 Audio was amplified 4x for louder volume")
    print("🔧 STT parameters fixed (using 'file' field)")

if __name__ == "__main__":
    car_demo_loud()


