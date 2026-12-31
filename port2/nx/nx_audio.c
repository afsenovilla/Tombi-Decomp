/* Nintendo Switch: the sound output (instead of SDL's audio device; port2/runtime/sdl.c, nx_audio.h).
 *
 * SDL 2.28's Switch driver waits, after each buffer, until it sees that buffer in the "playing" state, and runs on the
 * game's own core at its priority: when the game keeps the core for longer than a buffer lasts, the buffer goes from
 * queued to done unseen, and the driver waits for ever (no sound from then on).  Here a thread of its own, on another
 * core and above the game's priority, refills whichever buffers are done and starts the voice again if it ran dry. */
#include <switch.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include "nx_audio.h"

#define FRAMES 512      /* of 44.1 kHz stereo in a buffer: 11.6 ms */
#define BUFS 4
#define BUF_BYTES (FRAMES * 4)

static const AudioRendererConfig config = {.output_rate = AudioRendererOutputRate_48kHz,
                                           .num_voices = 4,      /* (a stereo voice takes two) */
                                           .num_effects = 0,
                                           .num_sinks = 1,
                                           .num_mix_objs = 1,
                                           .num_mix_buffers = 2};
static AudioDriver drv;
static AudioDriverWaveBuf wb[BUFS];
static u8 *pool;
static Thread thread;
static RMutex lock;
static volatile int running, quit;
static void (*callback)(void *, unsigned char *, int);

/* Thread that fills the sound buffers. */
static void audio_thread(void *u) {
    (void)u;
    while (!quit) {
        for (int i = 0; i < BUFS && running; i++) {
            if (wb[i].state != AudioDriverWaveBufState_Free && wb[i].state != AudioDriverWaveBufState_Done) continue;
            u8 *p = pool + i * BUF_BYTES;
            memset(p, 0, BUF_BYTES);
            rmutexLock(&lock);
            callback(NULL, p, BUF_BYTES);
            rmutexUnlock(&lock);
            armDCacheFlush(p, BUF_BYTES);
            audrvVoiceAddWaveBuf(&drv, 0, &wb[i]);
        }
        if (running && !audrvVoiceIsPlaying(&drv, 0)) audrvVoiceStart(&drv, 0);
        audrvUpdate(&drv);
        audrenWaitFrame();      /* (5 ms) */
    }
}

/* Opens the sound. "cb" gives the samples. */
int port_nx_audio_open(void (*cb)(void *, unsigned char *, int)) {
    static const u8 channels[2] = {0, 1};
    const size_t size = (BUFS * BUF_BYTES + 0xFFF) & ~(size_t)0xFFF;
    Result r;
    callback = cb;
    running = quit = 0;
    rmutexInit(&lock);
    if (!(pool = memalign(0x1000, size))) return 0;
    memset(pool, 0, size);
    if (R_FAILED(r = audrenInitialize(&config))) goto no_service;
    if (R_FAILED(r = audrvCreate(&drv, &config, 2))) goto no_driver;
    audrvMemPoolAttach(&drv, audrvMemPoolAdd(&drv, pool, size));
    audrvDeviceSinkAdd(&drv, AUDREN_DEFAULT_DEVICE_NAME, 2, channels);
    if (R_FAILED(r = audrvUpdate(&drv)) || R_FAILED(r = audrenStartAudioRenderer())) goto no_start;
    if (!audrvVoiceInit(&drv, 0, 2, PcmFormat_Int16, 44100)) {
        r = MAKERESULT(Module_Libnx, LibnxError_OutOfMemory);
        goto no_start;
    }
    audrvVoiceSetDestinationMix(&drv, 0, AUDREN_FINAL_MIX_ID);
    audrvVoiceSetMixFactor(&drv, 0, 1.0f, 0, 0);
    audrvVoiceSetMixFactor(&drv, 0, 0.0f, 0, 1);
    audrvVoiceSetMixFactor(&drv, 0, 0.0f, 1, 0);
    audrvVoiceSetMixFactor(&drv, 0, 1.0f, 1, 1);
    memset(wb, 0, sizeof wb);
    for (int i = 0; i < BUFS; i++) {
        wb[i].data_raw = pool;
        wb[i].size = BUFS * BUF_BYTES;
        wb[i].start_sample_offset = i * FRAMES;
        wb[i].end_sample_offset = (i + 1) * FRAMES;
    }
    if (R_FAILED(r = threadCreate(&thread, audio_thread, NULL, NULL, 0x40000, 0x2B, 1))) goto no_start;
    if (R_FAILED(r = threadStart(&thread))) {
        threadClose(&thread);
        goto no_start;
    }
    return 1;
no_start:
    audrvClose(&drv);
no_driver:
    audrenExit();
no_service:
    free(pool);
    pool = NULL;
    fprintf(stderr, "[nx] no sound: 0x%x\n", (unsigned)r);
    return 0;
}
/* Stops the sound or lets it go on. */
void port_nx_audio_pause(int on) { running = !on; }
/* Holds the sound thread while the data change. */
void port_nx_audio_lock(void) { rmutexLock(&lock); }
/* Lets the sound thread go on. */
void port_nx_audio_unlock(void) { rmutexUnlock(&lock); }
/* Closes the sound. */
void port_nx_audio_close(void) {
    if (!pool) return;
    quit = 1;
    threadWaitForExit(&thread);
    threadClose(&thread);
    audrvClose(&drv);
    audrenExit();
    free(pool);
    pool = NULL;
}
