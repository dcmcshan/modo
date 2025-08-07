import network
import urequests
import time
import machine
import json
import gc
import math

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
    """Generate TTS response"""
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

def play_audio_loud(audio_data):
    """Play TTS audio with amplification"""
    if not audio_data:
        return False
    
    try:
        print("🔊 Playing audio...")
        
        # Amplify the audio for better volume
        amplified_data = bytearray()
        for i in range(0, len(audio_data), 2):
            if i + 1 < len(audio_data):
                sample = int.from_bytes(audio_data[i:i+2], 'little', True)
                # 2.5x amplification with overflow protection
                amplified_sample = max(-32767, min(32767, int(sample * 2.5)))
                amplified_data.extend(amplified_sample.to_bytes(2, 'little', True))
        
        # Setup I2S for playback
        i2s_out = machine.I2S(1,
                             sck=machine.Pin(I2S_BCLK),
                             ws=machine.Pin(I2S_WCLK),
                             sd=machine.Pin(I2S_DOUT),
                             mode=machine.I2S.TX,
                             bits=16,
                             format=machine.I2S.MONO,
                             rate=16000,
                             ibuf=2048)
        
        # Play amplified audio
        chunk_size = 512
        for i in range(0, len(amplified_data), chunk_size):
            chunk = amplified_data[i:i+chunk_size]
            if len(chunk) % 2 != 0:
                chunk = chunk[:-1]
            i2s_out.write(chunk)
            time.sleep_ms(1)
        
        time.sleep(1)
        i2s_out.deinit()
        print("✅ Audio playback complete")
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
                
                # Show listening progress
                if bytes_recorded % 32000 == 0:
                    print(".", end="")
            
            if time.ticks_diff(time.ticks_ms(), start_time) > (duration_seconds + 2) * 1000:
                break
        
        i2s_mic.deinit()
        print(f"\n✅ Recording complete: {bytes_recorded} bytes")
        
        # Quick audio level check
        if bytes_recorded >= 100:
            max_amp = 0
            for i in range(0, min(2000, bytes_recorded), 2):
                if i + 1 < bytes_recorded:
                    sample = abs(int.from_bytes(audio_buffer[i:i+2], 'little', True))
                    max_amp = max(max_amp, sample)
            
            print(f"📊 Audio level: {max_amp}")
            if max_amp > 10000:
                print("✅ Good audio detected")
            elif max_amp > 1000:
                print("⚠️ Quiet audio detected")
            else:
                print("❌ Very low audio - speak louder")
        
        return audio_buffer[:bytes_recorded]
        
    except Exception as e:
        print(f"❌ Recording failed: {e}")
        return None

def transcribe_audio(audio_data):
    """Transcribe audio using ElevenLabs STT"""
    if not audio_data:
        return None
    
    print(f"🔤 Understanding what you said...")
    
    try:
        boundary = "----WebKitFormBoundary7MA4YWxkTrZu0gW"
        body = bytearray()
        
        # Add model_id field
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="model_id"\r\n\r\n'.encode())
        body.extend('whisper-1\r\n'.encode())
        
        # Add audio file
        body.extend(f'--{boundary}\r\n'.encode())
        body.extend('Content-Disposition: form-data; name="file"; filename="response.wav"\r\n'.encode())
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
            print(f"✅ You said: '{text}'")
            return text
        else:
            print(f"❌ STT failed: {response.status_code}")
            return None
            
    except Exception as e:
        print(f"❌ STT error: {e}")
        return None
    finally:
        try:
            response.close()
        except:
            pass

def conversation_demo():
    """Conversational demo that asks a question and listens for response"""
    print("=== Modo Conversation Demo ===")
    print("The watch will ask you a question and listen for your response!")
    print()
    
    if not connect_wifi():
        return
    
    # Conversation questions
    questions = [
        "How are you today?",
        "What is your favorite color?",
        "What did you have for breakfast?"
    ]
    
    print("🎬 Starting conversation...")
    
    for i, question in enumerate(questions):
        print(f"\n--- Question {i + 1} ---")
        
        # Step 1: Ask the question
        print(f"💬 Asking: {question}")
        question_audio = generate_tts(question)
        
        if question_audio:
            play_audio_loud(question_audio)
            
            # Brief pause after question
            time.sleep(1)
            
            # Step 2: Listen for response
            response_audio = record_pdm_audio(duration_seconds=4)
            
            if response_audio:
                # Step 3: Transcribe the response
                user_response = transcribe_audio(response_audio)
                
                if user_response:
                    # Step 4: Generate a follow-up response
                    if i == 0:  # "How are you today?"
                        if "good" in user_response.lower() or "great" in user_response.lower() or "fine" in user_response.lower():
                            follow_up = f"That's wonderful to hear! You said you're {user_response.lower()}."
                        elif "bad" in user_response.lower() or "tired" in user_response.lower():
                            follow_up = f"I'm sorry to hear that. You said you're {user_response.lower()}. I hope your day gets better."
                        else:
                            follow_up = f"Thanks for sharing! You said: {user_response}"
                    
                    elif i == 1:  # "What is your favorite color?"
                        follow_up = f"Nice choice! {user_response} is a beautiful color."
                    
                    elif i == 2:  # "What did you have for breakfast?"
                        follow_up = f"That sounds delicious! You had {user_response} for breakfast."
                    
                    # Step 5: Play the follow-up response
                    print(f"💬 Responding: {follow_up}")
                    response_audio = generate_tts(follow_up)
                    
                    if response_audio:
                        play_audio_loud(response_audio)
                else:
                    # Couldn't understand response
                    sorry_msg = "I'm sorry, I didn't quite catch that. Let's try the next question."
                    sorry_audio = generate_tts(sorry_msg)
                    if sorry_audio:
                        play_audio_loud(sorry_audio)
            else:
                # Recording failed
                error_msg = "I had trouble hearing you. Let's continue."
                error_audio = generate_tts(error_msg)
                if error_audio:
                    play_audio_loud(error_audio)
        
        print(f"✅ Question {i + 1} complete")
        time.sleep(2)  # Pause between questions
        gc.collect()
    
    # End of conversation
    print("\n🎉 Conversation complete!")
    goodbye_msg = "Thank you for chatting with me! That was fun."
    goodbye_audio = generate_tts(goodbye_msg)
    if goodbye_audio:
        play_audio_loud(goodbye_audio)
    
    print("✅ Demo finished - the watch had a conversation with you!")

if __name__ == "__main__":
    conversation_demo()


