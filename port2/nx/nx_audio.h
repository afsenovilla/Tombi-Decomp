/* Nintendo Switch: the sound output (nx_audio.c) under the names port2/runtime/sdl.c uses for SDL's audio device. */
#ifndef PORT_NX_AUDIO_H
#define PORT_NX_AUDIO_H
int port_nx_audio_open(void (*cb)(void *, unsigned char *, int));   /* 44.1 kHz stereo s16; paused; 0 = no sound */
void port_nx_audio_pause(int on);
void port_nx_audio_lock(void);
void port_nx_audio_unlock(void);
void port_nx_audio_close(void);
int port_nx_docked(void);                                           /* main_nx.c: 1 on the television */
#ifdef PORT_NX_AUDIO_AS_SDL
#define SDL_OpenAudioDevice(name, capture, want, have, changes) ((void)(have), port_nx_audio_open((want)->callback))
#define SDL_PauseAudioDevice(dev, on) port_nx_audio_pause(on)
#define SDL_LockAudioDevice(dev) port_nx_audio_lock()
#define SDL_UnlockAudioDevice(dev) port_nx_audio_unlock()
#define SDL_CloseAudioDevice(dev) port_nx_audio_close()
#endif
#endif
