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
ELEVENLABS_STT_URL = "https://api.elevenlabs.io/v1/speech-to-text"

# Correct T-Watch S3 pins
PDM_CLK_PIN = 44   # PDM Clock
PDM_DATA_PIN = 47  # PDM Data
I2S_BCLK = 48      # Speaker pins
I2S_WCLK = 15
I2S_DOUT = 46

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
    """Generate TTS response using clean PCM format"""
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

def play_clean_audio(audio_data):
    """Play TTS audio with NO amplification - clean audio only"""
    if not audio_data:
        return False
    
    try:
        print("🔊 Playing clean audio...")
        
        # Setup I2S for playback - NO AMPLIFICATION
        i2s_out = machine.I2S(1,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play raw PCM data with NO processing
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            # NO AMPLIFICATION - raw PCM
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(1)
        i2s_out.deinit()
        print("✅ Clean audio playback complete")
        return True
        
    except Exception as e:
        print(f"❌ Audio playback error: {e}")
        return False

def record_pdm_audio(duration_seconds=4):
    """Record audio using PDM microphone"""
    print(f"🎤 Listening for {duration_seconds} seconds...")
    
    try:
        i2s_mic = machine.I2S(0,
                             sck=machine.Pin(PDM_CLK_PIN),
                             ws=machine.Pin(PDM_CLK_PIN),
                             sd=machine.Pin(PDM_DATA_PIN),
                             mode=machine.I2S.RX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=4096)
        
        samples_needed = 16000 * duration_seconds * 2
        audio_buffer = bytearray(samples_needed)
        bytes_recorded = 0
        
        print("🎤 Recording your response...")
        start_time = time.ticks_ms()
        
        while bytes_recorded < samples_needed:
            chunk = bytearray(1024)
            bytes_read = i2s_mic.readinto(chunk)
            if bytes_read > 0:
                end_pos = min(bytes_recorded + bytes_read, samples_needed)
                audio_buffer[bytes_recorded:end_pos] = chunk[:end_pos - bytes_recorded]
                bytes_recorded = end_pos
                
                if bytes_recorded % 32000 == 0:
                    print(".", end="")
            
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 2) * 1000:
                break
        
        i2s_mic.deinit()
        print(f"\n✅ Recording complete: {bytes_recorded} bytes")
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording failed: {e}")
        return None

def transcribe_audio_correct(audio_data):
    """Transcribe audio using correct ElevenLabs STT format"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing {len(audio_data)} bytes...")
    
    try:
        # Create correct multipart form data
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        body = bytearray()
        
        # IMPORTANT: Add the audio file with correct field name "file"
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="audio.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(audio_data)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        print("📤 Sending to ElevenLabs STT...")
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        print(f"📥 STT Response: {response.status_code}")
        
        if response.status_code == 200:
            result = json.loads(response.text)
            text = result.get('text', '').strip()
            print(f"✅ You said: '{text}'")
            return text
        else:
            print(f"❌ STT failed: {response.status_code}")
            try:
                error_detail = response.text
                print(f"Error details: {error_detail}")
            except:
                pass
            return None
            
    except Exception as e:
        print(f"❌ STT error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def simple_conversation():
    """Simple conversation demo with clean audio"""
    print("=== Clean Conversation Demo ===")
    print("Clean TTS playback (no amplification)")
    print("Fixed STT API calls")
    print()
    
    if not connect_wifi():
        return
    
    print("🎬 Starting conversation...")
    
    # Simple conversation flow
    for round_num in range(2):
        print(f"\n--- Round {round_num + 1} ---")
        
        # Step 1: Ask "How are you today?"
        question = "How are you today?"
        print(f"💬 Asking: {question}")
        
        question_audio = generate_tts(question)
        if question_audio:
            play_clean_audio(question_audio)
            time.sleep(1)  # Brief pause
            
            # Step 2: Listen for response
            response_audio = record_pdm_audio(duration_seconds=4)
            
            if response_audio:
                # Step 3: Transcribe response
                user_response = transcribe_audio_correct(response_audio)
                
                if user_response:
                    # Step 4: Generate follow-up
                    follow_up = f"Thank you for sharing! You said: {user_response}"
                    print(f"💬 Responding: {follow_up}")
                    
                    response_tts = generate_tts(follow_up)
                    if response_tts:
                        play_clean_audio(response_tts)
                else:
                    # STT failed
                    sorry_msg = "I'm sorry, I didn't understand. Let's try again."
                    sorry_audio = generate_tts(sorry_msg)
                    if sorry_audio:
                        play_clean_audio(sorry_audio)
            else:
                # Recording failed
                error_msg = "I had trouble hearing you."
                error_audio = generate_tts(error_msg)
                if error_audio:
                    play_clean_audio(error_audio)
        
        print(f"✅ Round {round_num + 1} complete")
        time.sleep(2)
        gc.collect()
    
    # End conversation
    print("\n🎉 Conversation complete!")
    goodbye = "Thank you for talking with me!"
    goodbye_audio = generate_tts(goodbye)
    if goodbye_audio:
        play_clean_audio(goodbye_audio)

if __name__ == "__main__":
    simple_conversation()


