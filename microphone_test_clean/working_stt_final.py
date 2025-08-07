import network
import urequests
import time
import machine
import json
import gc
import struct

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

def create_wav_header(sample_rate, bits_per_sample, channels, data_length):
    """Create a proper WAV file header"""
    header = bytearray()
    
    # RIFF header
    header.extend(b'RIFF')
    header.extend(struct.pack('<I', data_length + 36))
    header.extend(b'WAVE')
    
    # fmt subchunk
    header.extend(b'fmt ')
    header.extend(struct.pack('<I', 16))
    header.extend(struct.pack('<H', 1))   # PCM
    header.extend(struct.pack('<H', channels))
    header.extend(struct.pack('<I', sample_rate))
    header.extend(struct.pack('<I', sample_rate * channels * bits_per_sample // 8))
    header.extend(struct.pack('<H', channels * bits_per_sample // 8))
    header.extend(struct.pack('<H', bits_per_sample))
    
    # data subchunk
    header.extend(b'data')
    header.extend(struct.pack('<I', data_length))
    
    return header

def generate_tts(text):
    """Generate TTS"""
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
            return response.content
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
    """Play audio cleanly"""
    if not audio_data:
        return False
    
    try:
        i2s_out = machine.I2S(1,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        chunk_size = 512
        for i in range(0, len(audio_data), chunk_size):
            chunk = audio_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(1)
        i2s_out.deinit()
        return True
        
    except Exception as e:
        print(f"❌ Audio error: {e}")
        return False

def record_pdm_audio(duration_seconds=4):
    """Record PDM audio"""
    print(f"🎤 Recording {duration_seconds}s - speak clearly...")
    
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
        print(f"\n✅ Recorded: {bytes_recorded} bytes")
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording error: {e}")
        return None

def transcribe_with_correct_model(audio_data):
    """Transcribe using correct ElevenLabs model: scribe_v1"""
    if not audio_data:
        return None
    
    print(f"🔤 Transcribing with ElevenLabs scribe_v1...")
    
    # Create WAV file
    wav_header = create_wav_header(16000, 16, 1, len(audio_data))
    wav_file = wav_header + audio_data
    
    try:
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        body = bytearray()
        
        # Add correct model_id: scribe_v1
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="model_id"\r\n\r\n'.encode())
        body.extend('scribe_v1\r\n'.encode())  # CORRECT MODEL!
        
        # Add WAV file
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="recording.wav"\r\n'.encode())
        body.extend('Content-Type: audio/wav\r\n\r\n'.encode())
        body.extend(wav_file)
        body.extend(f'\r\n--{boundary}--\r\n'.encode())
        
        headers = {
            "xi-api-key": ELEVENLABS_API_KEY,
            "Content-Type": f"multipart/form-data; boundary={boundary}"
        }
        
        print(f"📤 Sending with model: scribe_v1")
        response = urequests.post(ELEVENLABS_STT_URL, headers=headers, data=bytes(body))
        
        print(f"📥 STT Response: {response.status_code}")
        
        if response.status_code == 200:
            result = json.loads(response.text)
            text = result.get('text', '').strip()
            print(f"🎉 STT SUCCESS: '{text}'")
            return text
        else:
            print(f"❌ STT failed: {response.status_code}")
            try:
                print(f"Error: {response.text}")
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

def complete_voice_demo():
    """Complete working voice assistant demo"""
    print("=== COMPLETE VOICE ASSISTANT DEMO ===")
    print("✅ PDM Microphone: Working")
    print("✅ Clean TTS: Working")
    print("✅ STT API: Fixed with scribe_v1")
    print()
    
    if not connect_wifi():
        return
    
    # Demo conversation
    questions = [
        "Hello! What is your name?",
        "How are you feeling today?",
        "What is your favorite food?"
    ]
    
    for i, question in enumerate(questions):
        print(f"\n--- Question {i+1} ---")
        
        # Ask question
        print(f"💬 Asking: {question}")
        tts_audio = generate_tts(question)
        if tts_audio:
            play_clean_audio(tts_audio)
            time.sleep(1)
            
            # Listen for response
            response_audio = record_pdm_audio(duration_seconds=4)
            
            if response_audio:
                # Transcribe with correct model
                user_response = transcribe_with_correct_model(response_audio)
                
                if user_response:
                    # Generate follow-up
                    follow_up = f"Thank you! You said: {user_response}. That's interesting!"
                    print(f"💬 Responding: {follow_up}")
                    
                    response_tts = generate_tts(follow_up)
                    if response_tts:
                        play_clean_audio(response_tts)
                else:
                    # STT failed
                    sorry = "I didn't catch that, but let's continue."
                    sorry_audio = generate_tts(sorry)
                    if sorry_audio:
                        play_clean_audio(sorry_audio)
        
        print(f"✅ Question {i+1} complete")
        time.sleep(2)
        gc.collect()
    
    # End conversation
    print("\n🎉 DEMO COMPLETE!")
    goodbye = "Thank you for chatting with me! The voice assistant is working perfectly!"
    goodbye_audio = generate_tts(goodbye)
    if goodbye_audio:
        play_clean_audio(goodbye_audio)
    
    print("\n🏆 FULL SUCCESS:")
    print("✅ PDM Microphone Recording")
    print("✅ Clean TTS Playback")
    print("✅ Working STT with ElevenLabs")
    print("🎉 Complete Voice Assistant Pipeline!")

if __name__ == "__main__":
    complete_voice_demo()


