#pragma once
#include <stdint.h>
#define GREGFORCE_FANFARE_RESOURCE "custom/music/Zelda MM - Dungeon Appears.wav_SEQ.xml_fanfare"
#define GREGFORCE_FANFARE_FONT "custom/fonts/Zelda MM - Dungeon Appears.wav_FONT.xml"
#ifdef __cplusplus
extern "C" {
#endif
int GregforceFanfare_Compatible(void);
extern uint16_t gGregforceFanfareSequence;
void Audio_PlayGregforceFanfare(void);
void Audio_StopGregforceFanfare(void);
#ifdef __cplusplus
}
#endif
