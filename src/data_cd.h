#ifndef DATA_CD_H
#define DATA_CD_H
#include "psx.h"

sint32 data_cd_install(void);
sint32 data_cd_mount(void);
sint32 data_cd_prepare(uint32 command, const uint8 *argument);
sint32 data_cd_stream_command(uint32 command, const uint8 *argument, uint8 *result);
uint32 load_speech_lens(void);
void load_speech_idx(void);
void discover_audio_sectors(uint32 grps);
uint32 speech_code(uint32 track);
uint32 speech_sector(uint32 grp);
uint32 speech_len(uint32 code);
extern uint32 music_sector;
#endif
