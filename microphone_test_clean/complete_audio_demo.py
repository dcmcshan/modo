# Complete STT→TTS→SFX Demo with Audio Playback
# MicroPython on T-Watch S3 with working ElevenLabs APIs

import network
import urequests as requests
import ujson as json
import time
import gc
from machine import I2S, Pin
import io

# Configuration
WIFI_SSID = "The Chateau"
WIFI_PASSWORD = "thechateau"
ELEVENLABS_API_KEY = "sk_28fa3270990d8ec72c810b841a0ed8a804527445ebd6d590"
ELEVENLABS_VOICE_ID = "21m00Tcm4TlvDq8ikWAM"  # Rachel voice

# T-Watch S3 I2S Audio Configuration
I2S_SCK_PIN = 41   # Serial Clock
I2S_WS_PIN = 42    # Word Select (LRCK)
I2S_SD_PIN = 2     # Serial Data
I2S_MIC_PIN = 1    # Microphone data pin

def connect_wifi():
    print("=== CONNECTING TO WIFI ===")
    wlan = network.WLAN(network.STA_IF)
    wlan.active(True)
    if not wlan.isconnected():
        print(f"Connecting to: {WIFI_SSID}")
        wlan.connect(WIFI_SSID, WIFI_PASSWORD)
        timeout = 20
        while not wlan.isconnected() and timeout > 0:
            print(f"Waiting... ({timeout}s)")
            time.sleep(1)
            timeout -= 1
    
    if wlan.isconnected():
        print(f"✅ WiFi connected! IP: {wlan.ifconfig()[0]}")
        return True
    else:
        print("❌ WiFi connection failed!")
        return False

def setup_audio():
    """Setup I2S audio for T-Watch S3"""
    print("🔊 Setting up audio system...")
    try:
        # Initialize I2S for audio output
        audio_out = I2S(
            0,
            sck=Pin(I2S_SCK_PIN),
            ws=Pin(I2S_WS_PIN), 
            sd=Pin(I2S_SD_PIN),
            mode=I2S.TX,
            bits=16,
            format=I2S.STEREO,
            rate=44100,
            ibuf=40000
        )
        print("✅ Audio output initialized")
        return audio_out
    except Exception as e:
        print(f"❌ Audio setup failed: {e}")
        return None

def play_audio_data(audio_out, audio_data):
    """Play audio data through I2S"""
    if not audio_out:
        print("❌ No audio output device")
        return False
        
    try:
        print(f"🔊 Playing audio: {len(audio_data)} bytes")
        
        # Convert mono to stereo if needed and amplify volume
        if len(audio_data) % 4 != 0:
            # Pad to ensure 4-byte alignment
            padding = 4 - (len(audio_data) % 4)
            audio_data += b'\x00' * padding
        
        # Simple volume boost - duplicate and amplify
        boosted_audio = bytearray()
        for i in range(0, len(audio_data), 2):
            if i + 1 < len(audio_data):
                # Get 16-bit sample
                sample = int.from_bytes(audio_data[i:i+2], 'little', True)
                # Amplify by 3x (clamp to prevent overflow)
                sample = max(-32768, min(32767, sample * 3))
                sample_bytes = sample.to_bytes(2, 'little', True)
                # Duplicate for stereo (left and right channels)
                boosted_audio.extend(sample_bytes)
                boosted_audio.extend(sample_bytes)
        
        # Write audio data to I2S
        audio_out.write(boosted_audio)
        
        # Wait for playback to complete
        time.sleep(len(audio_data) / (44100 * 2))  # Approximate duration
        
        print("✅ Audio playback complete")
        return True
        
    except Exception as e:
        print(f"❌ Audio playback failed: {e}")
        return False

def record_audio_for_stt():
    """Record audio from T-Watch S3 microphone for STT"""
    print("🎤 Recording audio for STT...")
    try:
        # Initialize I2S for microphone input
        audio_in = I2S(
            1,
            sck=Pin(I2S_SCK_PIN),
            ws=Pin(I2S_WS_PIN),
            sd=Pin(I2S_MIC_PIN),
            mode=I2S.RX,
            bits=16,
            format=I2S.MONO,
            rate=16000,  # 16kHz for STT
            ibuf=20000
        )
        
        print("🎤 Recording 3 seconds... SPEAK NOW!")
        
        # Record for 3 seconds
        samples_to_read = 16000 * 3 * 2  # 16kHz * 3 seconds * 2 bytes per sample
        audio_data = bytearray(samples_to_read)
        audio_in.readinto(audio_data)
        
        # Clean up
        audio_in.deinit()
        
        print(f"✅ Recorded {len(audio_data)} bytes of audio")
        return bytes(audio_data)
        
    except Exception as e:
        print(f"❌ Audio recording failed: {e}")
        return None

def create_wav_header(data_size, sample_rate=16000, bits_per_sample=16, channels=1):
    """Create WAV file header for audio data"""
    byte_rate = sample_rate * channels * bits_per_sample // 8
    block_align = channels * bits_per_sample // 8
    
    header = bytearray(44)
    # RIFF header
    header[0:4] = b'RIFF'
    header[4:8] = (data_size + 36).to_bytes(4, 'little')
    header[8:12] = b'WAVE'
    # fmt chunk
    header[12:16] = b'fmt '
    header[16:20] = (16).to_bytes(4, 'little')  # PCM format chunk size
    header[20:22] = (1).to_bytes(2, 'little')   # PCM format
    header[22:24] = channels.to_bytes(2, 'little')
    header[24:28] = sample_rate.to_bytes(4, 'little')
    header[28:32] = byte_rate.to_bytes(4, 'little')
    header[32:34] = block_align.to_bytes(2, 'little')
    header[34:36] = bits_per_sample.to_bytes(2, 'little')
    # data chunk
    header[36:40] = b'data'
    header[40:44] = data_size.to_bytes(4, 'little')
    
    return bytes(header)

def test_stt_with_recording():
    """Test STT with actual microphone recording"""
    print("\n=== STT TEST WITH REAL RECORDING ===")
    
    # Record audio
    audio_data = record_audio_for_stt()
    if not audio_data:
        return False, "No audio recorded"
    
    # Create WAV file with header
    wav_header = create_wav_header(len(audio_data))
    wav_data = wav_header + audio_data
    
    # Send to ElevenLabs STT API
    url = "https://api.elevenlabs.io/v1/speech-to-text"
    headers = {
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    print(f"🔗 STT URL: {url}")
    print(f"📤 Sending {len(wav_data)} bytes of WAV audio...")
    
    try:
        # Send audio file
        files = {'audio': ('recording.wav', wav_data, 'audio/wav')}
        response = requests.post(url, headers=headers, files=files)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            result = response.json()
            transcript = result.get('text', 'No transcript')
            print(f"✅ STT SUCCESS: '{transcript}'")
            return True, transcript
        else:
            error_text = response.text[:200]
            print(f"❌ STT FAILED: {response.status_code}")
            print(f"Error: {error_text}")
            return False, f"HTTP {response.status_code}"
            
    except Exception as e:
        print(f"❌ STT Exception: {e}")
        return False, str(e)
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def test_tts_with_playback(text, audio_out):
    """Test TTS with audio playback"""
    print(f"\n=== TTS TEST WITH PLAYBACK ===")
    print(f"Text: '{text}'")
    
    url = f"https://api.elevenlabs.io/v1/text-to-speech/{ELEVENLABS_VOICE_ID}"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload_dict = {
        "text": text,
        "model_id": "eleven_multilingual_v2",
        "voice_settings": {
            "stability": 0.5,
            "similarity_boost": 0.75
        }
    }
    
    payload_json = json.dumps(payload_dict)
    
    try:
        print("🌐 Generating TTS audio...")
        response = requests.post(url, headers=headers, data=payload_json)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ TTS SUCCESS: {len(audio_data)} bytes")
            
            # Play the audio with volume boost
            play_success = play_audio_data(audio_out, audio_data)
            return play_success, audio_data
        else:
            print(f"❌ TTS FAILED: {response.status_code}")
            return False, None
            
    except Exception as e:
        print(f"❌ TTS Exception: {e}")
        return False, None
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def test_sfx_with_playback(prompt, audio_out):
    """Test SFX with audio playback"""
    print(f"\n=== SFX TEST WITH PLAYBACK ===")
    print(f"Prompt: '{prompt}'")
    
    url = "https://api.elevenlabs.io/v1/sound-generation"
    headers = {
        'Content-Type': 'application/json',
        'xi-api-key': ELEVENLABS_API_KEY
    }
    
    payload_dict = {
        "text": f"Sound effects for: {prompt}",
        "duration_seconds": 3,
        "prompt_influence": 0.3
    }
    
    payload_json = json.dumps(payload_dict)
    
    try:
        print("🌐 Generating SFX audio...")
        response = requests.post(url, headers=headers, data=payload_json)
        print(f"📥 Response Code: {response.status_code}")
        
        if response.status_code == 200:
            audio_data = response.content
            print(f"✅ SFX SUCCESS: {len(audio_data)} bytes")
            
            # Play the audio
            play_success = play_audio_data(audio_out, audio_data)
            return play_success
        else:
            print(f"❌ SFX FAILED: {response.status_code}")
            return False
            
    except Exception as e:
        print(f"❌ SFX Exception: {e}")
        return False
    finally:
        try:
            response.close()
        except:
            pass
        gc.collect()

def main():
    print("=== COMPLETE STT→TTS→SFX AUDIO DEMO ===")
    print("MicroPython on T-Watch S3")
    print("With LOUD audio playback!")
    
    if not connect_wifi():
        print("❌ Cannot continue without WiFi")
        return
    
    # Setup audio system
    audio_out = setup_audio()
    if not audio_out:
        print("❌ Cannot continue without audio")
        return
    
    print("\n" + "="*50)
    print("=== FULL PIPELINE TEST ===")
    
    # Step 1: Record and transcribe speech
    print("\n🎤 STEP 1: Speech-to-Text")
    stt_success, transcript = test_stt_with_recording()
    
    if stt_success and transcript and transcript.strip():
        print(f"📝 Transcript: '{transcript}'")
        
        # Step 2: Convert transcript back to speech
        print("\n🗣️ STEP 2: Text-to-Speech")
        tts_success, audio_data = test_tts_with_playback(transcript, audio_out)
        
        if tts_success:
            # Step 3: Generate sound effects based on transcript
            print("\n🎵 STEP 3: Sound Effects")
            sfx_success = test_sfx_with_playback(transcript, audio_out)
            
            print("\n" + "="*50)
            print("=== PIPELINE COMPLETE ===")
            print(f"STT: ✅ SUCCESS - '{transcript}'")
            print(f"TTS: ✅ SUCCESS - Played back")
            print(f"SFX: {'✅ SUCCESS' if sfx_success else '❌ FAILED'}")
            print("🎉 FULL STT→TTS→SFX PIPELINE WORKING!")
        else:
            print("❌ TTS failed, skipping SFX")
    else:
        print("❌ STT failed or no speech detected")
        print("Testing TTS and SFX with sample text...")
        
        # Fallback: test with sample text
        sample_text = "Hello, this is a test of the audio system"
        test_tts_with_playback(sample_text, audio_out)
        test_sfx_with_playback("thunder and rain", audio_out)
    
    # Cleanup
    if audio_out:
        audio_out.deinit()
    
    print("\n=== DEMO COMPLETE ===")

if __name__ == "__main__":
    main()