#pragma once
void musicStart(void);
void musicUpdate(void);
void musicAfterKeyboard(void);
void musicToggle(void);
void musicStop(void);
const char *musicLabel(void);

// One sound per user action. A later, more specific result wins this frame.
typedef enum {
#define EFFECT(id, file) SE_##id,
#include "effects.def"
#undef EFFECT
    SE_COUNT
} SoundEffect;
void soundCue(SoundEffect effect);
void soundFlush(void);
