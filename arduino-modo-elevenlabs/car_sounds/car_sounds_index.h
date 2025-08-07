#ifndef CAR_SOUNDS_INDEX_H
#define CAR_SOUNDS_INDEX_H

// Auto-generated car sounds index

#include "braking.h"
#include "tire_screech.h"
#include "idling.h"
#include "gear_shift.h"
#include "ignition.h"
#include "engine_start.h"
#include "backup.h"
#include "acceleration.h"
#include "horn.h"

// Car sound definitions
typedef struct {
    const char* name;
    const int16_t* data;
    const unsigned int length;
} car_sound_t;

const car_sound_t car_sounds[] = {
    {"braking", braking, braking_len},
    {"tire_screech", tire_screech, tire_screech_len},
    {"idling", idling, idling_len},
    {"gear_shift", gear_shift, gear_shift_len},
    {"ignition", ignition, ignition_len},
    {"engine_start", engine_start, engine_start_len},
    {"backup", backup, backup_len},
    {"acceleration", acceleration, acceleration_len},
    {"horn", horn, horn_len},
};

const int car_sounds_count = 9;

#endif
