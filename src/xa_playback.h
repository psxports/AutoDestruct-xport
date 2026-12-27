#ifndef XA_PLAYBACK_H
#define XA_PLAYBACK_H

#include "xport.h"

extern uint32 radio_track, game_paused, hold_music;

void xa_set_mode(void);
uint32 xa_pause(void);
void xa_suspend_music(void);
sint32 xa_interrupt_music(void);
uint32 xa_resume_music(void);
void xa_continue(void);
void xa_play_music(uint32 channel);
void xa_reset_loop(void);
void xa_update_music(void);
void xa_play_speech(uint32 track);
void xa_reset_seek(void);
uint32 xa_begin_radio(void);
sint32 xa_update_radio(uint32 track);
void xa_update_speech(void);
void xa_snapshot(void);
uint32 xa_unpause(void);
void xa_reset_playback(void);
#endif
