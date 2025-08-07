#ifndef TTS_INDEX_H
#define TTS_INDEX_H

// Auto-generated TTS index

#include "backing_up.h"
#include "slow_down.h"
#include "lets_go.h"
#include "hello_modo.h"

// TTS definitions
typedef struct {
    const char* name;
    const char* text;
    const int16_t* data;
    const unsigned int length;
} tts_audio_t;

const tts_audio_t tts_library[] = {
    {"backing_up", "Backing up", backing_up, backing_up_len},
    {"slow_down", "Slow down", slow_down, slow_down_len},
    {"lets_go", "Let's go", lets_go, lets_go_len},
    {"hello_modo", "Hello, modo", hello_modo, hello_modo_len},
};

const int tts_count = 4;

#endif
