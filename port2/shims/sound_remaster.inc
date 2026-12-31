/* The remastered soundtrack of Tomba! Special Edition (Limited Run Games, Steam), included by sound.c.
 *
 * `--music-pak PATH` names the Steam game's assets/ost.pak: a plain zip of 49 WAV files (16-bit stereo, 48 kHz), one per
 * song of the game.  It is read from the player's own install; nothing of it is in the repository.  When a sequence
 * the game opens (SsSeqOpen) is one of the songs below, the sequence is not played on the SPU voices: the song's WAV
 * plays instead, from the start, and loops where the game's own sequence loops (the NRPN 20 / 30 points, converted to
 * the WAV's samples).  Everything else stays the game's: which song plays when (the game picks the sequence, so a
 * room's own song stops and the area's comes back exactly as on the console), the sequence volume of SsSeqSetVol (the
 * area volumes and every fade), the main volume, pause (SsSeqPlay mode 0), stop and close.  Sound effects, the movies'
 * XA audio and the few sequences without a remastered song (the 7-second jingle of the options files) keep the SPU.
 *
 * The songs are found by a hash of the sequence's first 256 bytes, which is the same on every disc the port runs
 * (each version loads the same SOUND/S_*.SEQ files).  The table (tools/remaster_music.py makes it, and documents how
 * each loop point was found) gives each song's loop in the WAV's 48 kHz frames: where the WAV is as long as the game's
 * sequence, the sequence's loop start; where LRG's arrangement is longer or shorter, the whole WAV, its start scaled by
 * the tempo, or a start found by matching the WAV's own repeated audio (The Mermaid's Singing Rock).
 *
 * A song is inflated (miniz, as the .chd reader) and decoded when the game opens its sequence; the last few stay in
 * memory, as a room change often comes back to the song it left.  Mixed at the device's rate with linear interpolation,
 * after the SPU voices, before the main volume. */

const char *port_music_pak;                 /* --music-pak PATH: the Steam game's assets/ost.pak (0: the game's music) */

typedef struct {
    u32 hash;                               /* FNV-1a of the sequence's first 256 bytes */
    const char *file;                       /* the entry of ost.pak */
    u32 loop_start, loop_end;               /* 48 kHz frames; loop_end 0 = the WAV's end */
    int once;                               /* the sequence has no loop: the song plays once and the sequence ends */
} RemasterSong;
static const RemasterSong remaster_songs[] = {
#include "sound_remaster_table.inc"
};
#define NREMASTER (int)(sizeof remaster_songs / sizeof remaster_songs[0])

typedef struct {
    int song;                               /* index in remaster_songs, -1: free */
    s16 *pcm;                               /* stereo frames, 48 kHz */
    u32 frames;
    unsigned use;                           /* the cache's clock */
    int refs;                               /* sequences playing it */
} RemasterPcm;
#define NREMASTER_CACHE 3
static RemasterPcm remaster_cache[NREMASTER_CACHE] = { { -1 }, { -1 }, { -1 } };
static unsigned remaster_clock;

typedef struct {
    char name[64];
    u32 local, csize, usize;
    int method;
} PakEntry;
static PakEntry *pak_dir;
static int pak_n, pak_state;                /* 0: not read yet, 1: read, -1: unusable */

/* Reads a little-endian 16-bit number. */
static u32 rd16(const u8 *p) { return p[0] | p[1] << 8; }
/* Reads a little-endian 32-bit number. */
static u32 rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }

/* Opens the remastered music file the first time; returns whether it can be used. */
static int pak_open(void) {
    if (pak_state) return pak_state > 0;
    pak_state = -1;
    FILE *f = fopen(port_music_pak, "rb");
    if (!f) {
        port_printf("[port] music: cannot open %s: the game's own music plays\n", port_music_pak);
        return 0;
    }
    /* the end of central directory record: in the last 64 KB + 22 bytes */
    fseek(f, 0, SEEK_END);
    long size = ftell(f),
         tail = size < 65557 ? size : 65557;
    u8 *t = malloc(tail);
    u32 cd_off = 0, cd_size = 0, n = 0;
    int ok = 0;
    if (t && fseek(f, size - tail, SEEK_SET) == 0 && fread(t, 1, tail, f) == (size_t)tail)
        for (long i = tail - 22; i >= 0; i--)
            if (rd32(t + i) == 0x06054B50) {
                n = rd16(t + i + 10);
                cd_size = rd32(t + i + 12);
                cd_off = rd32(t + i + 16);
                ok = 1;
                break;
            }
    free(t);
    u8 *cd = ok ? malloc(cd_size) : 0;
    if (!cd || fseek(f, cd_off, SEEK_SET) || fread(cd, 1, cd_size, f) != cd_size) ok = 0;
    fclose(f);
    if (ok) pak_dir = calloc(n ? n : 1, sizeof *pak_dir);
    if (!ok || !pak_dir) {
        free(cd);
        port_printf("[port] music: %s is not a zip: the game's own music plays\n", port_music_pak);
        return 0;
    }
    for (u32 p = 0; pak_n < (int)n && p + 46 <= cd_size && rd32(cd + p) == 0x02014B50;) {
        u32 nl = rd16(cd + p + 28), xl = rd16(cd + p + 30), cl = rd16(cd + p + 32);
        PakEntry *e = &pak_dir[pak_n];
        if (nl < sizeof e->name && p + 46 + nl <= cd_size) {
            memcpy(e->name, cd + p + 46, nl);
            e->name[nl] = 0;
            e->method = rd16(cd + p + 10);
            e->csize = rd32(cd + p + 20);
            e->usize = rd32(cd + p + 24);
            e->local = rd32(cd + p + 42);
            pak_n++;
        }
        p += 46 + nl + xl + cl;
    }
    free(cd);
    int found = 0;
    for (int s = 0; s < NREMASTER; s++)
        for (int k = 0; k < pak_n; k++)
            if (!strcmp(pak_dir[k].name, remaster_songs[s].file)) {
                found++;
                break;
            }
    port_printf("[port] music: %s: %d of the %d remastered songs\n", port_music_pak, found, NREMASTER);
    if (!found) return 0;
    pak_state = 1;
    return 1;
}

extern void *tinfl_decompress_mem_to_heap(const void *src, size_t src_len, size_t *out_len, int flags);

/* the song's WAV, decoded (0: missing or unreadable).  Called without the audio lock: inflating takes a while. */
static s16 *pak_load(int song, u32 *frames) {
    const char *name = remaster_songs[song].file;
    PakEntry *e = 0;
    for (int k = 0; k < pak_n; k++)
        if (!strcmp(pak_dir[k].name, name)) e = &pak_dir[k];
    if (!e || (e->method != 0 && e->method != 8)) return 0;
    FILE *f = fopen(port_music_pak, "rb");
    if (!f) return 0;
    u8 lh[30];
    u8 *c = 0, *w = 0;
    size_t wn = 0;
    if (fseek(f, e->local, SEEK_SET) == 0 && fread(lh, 1, 30, f) == 30 && rd32(lh) == 0x04034B50 &&
        fseek(f, e->local + 30 + rd16(lh + 26) + rd16(lh + 28), SEEK_SET) == 0 && (c = malloc(e->csize ? e->csize : 1)) &&
        fread(c, 1, e->csize, f) == e->csize) {
        if (e->method == 8) w = tinfl_decompress_mem_to_heap(c, e->csize, &wn, 0);
        else {
            w = c;
            wn = e->csize;
            c = 0;
        }
    }
    fclose(f);
    free(c);
    if (!w) return 0;
    /* RIFF WAVE: 16-bit PCM, 1 or 2 channels, 48 kHz (the rate is checked: the loop points are in its frames) */
    s16 *pcm = 0;
    int ch = 0, bits = 0;
    u32 rate = 0;
    if (wn >= 12 && rd32(w) == 0x46464952 && rd32(w + 8) == 0x45564157)
        for (size_t p = 12; p + 8 <= wn;) {
            u32 id = rd32(w + p), sz = rd32(w + p + 4);
            if (id == 0x20746D66 && sz >= 16 && p + 24 <= wn) {   /* 'fmt ' */
                ch = rd16(w + p + 10);
                rate = rd32(w + p + 12);
                bits = rd16(w + p + 22);
                if (rd16(w + p + 8) != 1) bits = 0;
            } else if (id == 0x61746164) {                         /* 'data' */
                if (sz > wn - p - 8) sz = (u32)(wn - p - 8);
                if ((ch == 1 || ch == 2) && bits == 16 && rate == 48000) {
                    *frames = sz / (2 * ch);
                    pcm = malloc((size_t)*frames * 4 + 4);
                    if (pcm)
                        for (u32 i = 0; i < *frames; i++) {
                            const u8 *q = w + p + 8 + (size_t)i * 2 * ch;
                            pcm[2 * i] = (s16)rd16(q);
                            pcm[2 * i + 1] = (s16)rd16(q + 2 * (ch - 1));
                        }
                }
                break;
            }
            p += 8 + sz + (sz & 1);
        }
    free(w);
    if (!pcm) port_printf("[port] music: %s: not a 16-bit 48 kHz WAV\n", name);
    return pcm;
}

/* Finds the remastered track that matches a music sequence. */
static int remaster_find(const u8 *d) {
    u32 h = 0x811C9DC5u;
    for (int i = 0; i < 256; i++) h = (h ^ d[i]) * 0x01000193u;
    for (int s = 0; s < NREMASTER; s++)
        if (remaster_songs[s].hash == h) return s;
    if (port_verbose) {
        port_printf("[port] music: sequence %08X has no remastered song:", h);
        for (int i = 0; i < 48; i++) port_printf(" %02X", d[i]);
        port_printf("\n");
    }
    return -1;
}

/* SsSeqOpen: the cache slot of the sequence's remastered song, loaded (-1: the sequence plays on the SPU) */
static int remaster_attach(const u8 *d) {
    if (!port_music_pak || !pak_open()) return -1;
    int song = remaster_find(d);
    if (song < 0) return -1;
    LOCK();
    int slot = -1;
    for (int k = 0; k < NREMASTER_CACHE; k++)
        if (remaster_cache[k].song == song) slot = k;
    if (slot >= 0) {
        remaster_cache[slot].refs++;
        remaster_cache[slot].use = ++remaster_clock;
    }
    UNLOCK();
    if (slot >= 0) return slot;
    u32 frames = 0;
    s16 *pcm = pak_load(song, &frames);
    if (!pcm || frames < 2) {
        free(pcm);
        return -1;
    }
    LOCK();
    /* the least recently used slot that no sequence plays */
    for (int k = 0; k < NREMASTER_CACHE; k++)
        if (!remaster_cache[k].refs && (slot < 0 || remaster_cache[k].use < remaster_cache[slot].use)) slot = k;
    s16 *old = 0;
    if (slot >= 0) {
        RemasterPcm *c = &remaster_cache[slot];
        old = c->pcm;
        c->song = song;
        c->pcm = pcm;
        c->frames = frames;
        c->refs = 1;
        c->use = ++remaster_clock;
    }
    UNLOCK();
    free(old);
    if (slot < 0) free(pcm);
    else if (port_verbose)
        port_printf("[port] music: %s (%u frames, loop %u-%u)\n", remaster_songs[song].file, frames,
                    remaster_songs[song].loop_start, remaster_songs[song].loop_end ? remaster_songs[song].loop_end : frames);
    return slot;
}

/* the songs at the game's own sequence volumes come out softer than the SPU's rendering of the same sequences: this
   brings them to the same loudness (measured 2026-12-10: headless --dump-audio of 11 areas entered from the debug
   select, 25 s each, the SPU's RMS over the WAV's at gain 1 was 2.1 to 4.1, median 2.8) */
#define REMASTER_GAIN 2.8

/* the playing remastered songs, added to n frames of the mix (after the voices, the CD input and the reverb) */
static void remaster_mix(s16 *dst, int n) {
    const unsigned long long step = (((unsigned long long)48000 << 32) / RATE) << port_sound_half;
    for (int id = 0; id < NSEQ; id++) {
        Seq *s = &seqs[id];
        if (!s->used || !s->playing || s->rm < 0) continue;
        RemasterPcm *c = &remaster_cache[s->rm];
        const RemasterSong *g = &remaster_songs[c->song];
        u32 le = g->loop_end && g->loop_end <= c->frames ? g->loop_end : c->frames,
            ls = g->loop_start < le ? g->loop_start : 0;
        /* libsnd's gain: the sequence volume enters the voice volume that is then squared (libsnd_gain) */
        double k = REMASTER_GAIN * (1.0 / (16129.0 * 16384.0)) * 65536.0;
        int gl = (int)(k * s->vol_l * s->vol_l * main_l),
            gr = (int)(k * s->vol_r * s->vol_r * main_r);
        if (stereo_mono) gl = gr = (gl + gr) / 2;
        const s16 *pcm = c->pcm;
        for (int i = 0; i < n; i++) {
            u32 a = (u32)(s->rm_pos >> 32),
                b = a + 1 >= le ? (g->once ? a : ls) : a + 1,
                fr = (u32)(s->rm_pos >> 16) & 0xFFFF;
            int l = pcm[2 * a] + (int)(((pcm[2 * b] - pcm[2 * a]) * (long long)fr) >> 16),
                r = pcm[2 * a + 1] + (int)(((pcm[2 * b + 1] - pcm[2 * a + 1]) * (long long)fr) >> 16);
            if (stereo_mono) l = r = (l + r) / 2;
            l = dst[2 * i] + (int)(((long long)l * gl) >> 16);
            r = dst[2 * i + 1] + (int)(((long long)r * gr) >> 16);
            dst[2 * i] = l > 32767 ? 32767 : l < -32768 ? -32768 : l;
            dst[2 * i + 1] = r > 32767 ? 32767 : r < -32768 ? -32768 : r;
            s->rm_pos += step;
            if ((s->rm_pos >> 32) >= le) {
                if (g->once) {                 /* no loop: the sequence ends (SsIsEos) */
                    s->playing = 0;
                    s->rm_pos = 0;
                    break;
                }
                s->rm_pos -= (unsigned long long)(le - ls) << 32;
            }
        }
    }
}
