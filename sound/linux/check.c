// Standalone C test harness for sound/linux (no ffmpeg required, no audio hardware required).
#define _POSIX_C_SOURCE 200809L
#include "sound_linux.h"

#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static int checks = 0;
#define CHECK(cond) do { \
    checks++; \
    if (!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
} while (0)

static uint32_t le32_u(uint32_t v) { return v; }
static void put_le16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}
static void put_be16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}
static void put_be64(uint8_t *p, uint64_t v) {
    put_be32(p, (uint32_t)(v >> 32));
    put_be32(p + 4, (uint32_t)v);
}

static void write_file(const char *path, const void *data, size_t len) {
    FILE *fp = fopen(path, "wb");
    CHECK(fp != NULL);
    CHECK(fwrite(data, 1, len, fp) == len);
    CHECK(fclose(fp) == 0);
}

static void make_tmp(char *out, size_t cap, const char *name) {
    const char *dir = getenv("SOUND_TEST_DIR");
    if (!dir) dir = "/tmp";
    snprintf(out, cap, "%s/%s", dir, name);
}

// ---- WAV builder ----

static void write_wav_pcm(const char *path, uint32_t rate, uint16_t ch, uint16_t bits,
                          const uint8_t *data, uint32_t data_bytes, bool is_float, bool extensible,
                          uint32_t ch_mask) {
    uint16_t block_align = (uint16_t)(ch * (bits / 8));
    uint32_t fmt_size = extensible ? 40 : 16;
    uint32_t riff_size = 4 + 8 + fmt_size + 8 + data_bytes;
    uint8_t *buf = calloc(1, 8 + riff_size);
    CHECK(buf != NULL);
    memcpy(buf, "RIFF", 4);
    put_le32(buf + 4, riff_size);
    memcpy(buf + 8, "WAVE", 4);
    memcpy(buf + 12, "fmt ", 4);
    put_le32(buf + 16, fmt_size);
    put_le16(buf + 20, extensible ? 0xFFFE : (is_float ? 3 : 1));
    put_le16(buf + 22, ch);
    put_le32(buf + 24, rate);
    put_le32(buf + 28, rate * block_align);
    put_le16(buf + 32, block_align);
    put_le16(buf + 34, bits);
    if (extensible) {
        put_le16(buf + 36, 22);
        put_le16(buf + 38, bits);
        put_le32(buf + 40, ch_mask);
        static const uint8_t g_pcm[16] = {
            0x01,0x00,0x00,0x00,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0xAA,0x00,0x38,0x9B,0x71
        };
        static const uint8_t g_flt[16] = {
            0x03,0x00,0x00,0x00,0x00,0x00,0x10,0x00,0x80,0x00,0x00,0xAA,0x00,0x38,0x9B,0x71
        };
        memcpy(buf + 44, is_float ? g_flt : g_pcm, 16);
    }
    size_t off = 20 + fmt_size;
    memcpy(buf + off, "data", 4);
    put_le32(buf + off + 4, data_bytes);
    memcpy(buf + off + 8, data, data_bytes);
    write_file(path, buf, 8 + riff_size);
    free(buf);
}

// ---- Tiny FLAC bitwriter & encoder ----

struct bw {
    uint8_t *buf;
    size_t len;
    size_t cap;
    uint64_t acc;
    int bits;
};

static void bw_init(struct bw *w) {
    memset(w, 0, sizeof *w);
    w->cap = 1024;
    w->buf = malloc(w->cap);
    CHECK(w->buf != NULL);
}

static void bw_free(struct bw *w) { free(w->buf); }

static void bw_byte(struct bw *w, uint8_t b) {
    if (w->len == w->cap) {
        w->cap *= 2;
        w->buf = realloc(w->buf, w->cap);
        CHECK(w->buf != NULL);
    }
    w->buf[w->len++] = b;
}

static void bw_bits(struct bw *w, uint64_t v, int n) {
    if (n > 32) {
        int hi = n - 32;
        bw_bits(w, v >> 32, hi);
        bw_bits(w, v & 0xFFFFFFFFULL, 32);
        return;
    }
    for (int i = n - 1; i >= 0; i--) {
        w->acc = (w->acc << 1) | ((v >> i) & 1ULL);
        w->bits++;
        if (w->bits == 8) {
            bw_byte(w, (uint8_t)w->acc);
            w->acc = 0;
            w->bits = 0;
        }
    }
}

static void bw_sbits(struct bw *w, int64_t v, int n) {
    uint64_t mask = (n == 64) ? ~0ULL : ((1ULL << n) - 1ULL);
    bw_bits(w, ((uint64_t)v) & mask, n);
}

static void bw_unary(struct bw *w, uint64_t q) {
    for (uint64_t i = 0; i < q; i++) bw_bits(w, 0, 1);
    bw_bits(w, 1, 1);
}

static void bw_align(struct bw *w) {
    if (w->bits > 0) bw_bits(w, 0, 8 - w->bits);
}

static uint8_t crc8_bytes(const uint8_t *p, size_t n) {
    uint8_t c = 0;
    for (size_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x07) : (uint8_t)(c << 1);
    }
    return c;
}

static void bw_utf8_u64(struct bw *w, uint64_t v) {
    if (v < 0x80) {
        bw_bits(w, v, 8);
    } else if (v < 0x800) {
        bw_bits(w, 0xC0 | (v >> 6), 8);
        bw_bits(w, 0x80 | (v & 0x3F), 8);
    } else {
        bw_bits(w, 0xE0 | (v >> 12), 8);
        bw_bits(w, 0x80 | ((v >> 6) & 0x3F), 8);
        bw_bits(w, 0x80 | (v & 0x3F), 8);
    }
}

static void bw_write_rice_residuals(struct bw *w, const int64_t *res, uint32_t count, int method, int k) {
    bw_bits(w, (uint64_t)method, 2); // 0=Rice, 1=Rice2
    bw_bits(w, 0, 4); // partition order 0 (1 partition)
    bw_bits(w, (uint64_t)k, method == 0 ? 4 : 5);
    for (uint32_t i = 0; i < count; i++) {
        int64_t s = res[i];
        uint64_t u = (s >= 0) ? ((uint64_t)s << 1) : (((uint64_t)(-s - 1) << 1) | 1ULL);
        uint64_t q = u >> k;
        uint64_t r = k > 0 ? (u & ((1ULL << k) - 1ULL)) : 0;
        bw_unary(w, q);
        if (k > 0) bw_bits(w, r, k);
    }
}

static void flac_write_header(struct bw *w, uint32_t block_size, uint32_t rate, uint32_t ch,
                              uint32_t bps, uint64_t total_samples, bool has_seektable,
                              uint64_t sp_sample, uint64_t sp_offset, uint16_t sp_samples) {
    bw_byte(w, 'f'); bw_byte(w, 'L'); bw_byte(w, 'a'); bw_byte(w, 'C');
    // STREAMINFO block
    bw_byte(w, has_seektable ? 0x00 : 0x80);
    bw_byte(w, 0); bw_byte(w, 0); bw_byte(w, 34);
    uint8_t si[34];
    memset(si, 0, sizeof si);
    put_be16(si, (uint16_t)block_size);
    put_be16(si + 2, (uint16_t)block_size);
    uint32_t packed = (rate << 12) | ((ch - 1) << 9) | ((bps - 1) << 4) | (uint32_t)(total_samples >> 32);
    put_be32(si + 10, packed);
    put_be32(si + 14, (uint32_t)(total_samples & 0xFFFFFFFFu));
    for (int i = 0; i < 34; i++) bw_byte(w, si[i]);

    if (has_seektable) {
        bw_byte(w, 0x83); // last + SEEKTABLE
        bw_byte(w, 0); bw_byte(w, 0); bw_byte(w, 18);
        uint8_t sp[18];
        put_be64(sp, sp_sample);
        put_be64(sp + 8, sp_offset);
        put_be16(sp + 16, sp_samples);
        for (int i = 0; i < 18; i++) bw_byte(w, sp[i]);
    }
}

static void flac_begin_frame(struct bw *w, uint32_t block_size, uint32_t rate,
                             uint32_t ch_assign, uint32_t bps, uint64_t frame_no, bool corrupt_crc) {
    size_t start = w->len;
    bw_bits(w, 0x3FFE, 14);
    bw_bits(w, 0, 1); // reserved
    bw_bits(w, 0, 1); // fixed blocksize
    bw_bits(w, 6, 4); // 8-bit (block_size - 1)
    uint32_t sr_code = 13; // 16-bit Hz
    if (rate == 44100) sr_code = 9;
    else if (rate == 48000) sr_code = 10;
    bw_bits(w, sr_code, 4);
    bw_bits(w, ch_assign, 4);
    uint32_t bps_code = 0; // from STREAMINFO
    (void)bps;
    bw_bits(w, bps_code, 3);
    bw_bits(w, 0, 1); // reserved
    bw_utf8_u64(w, frame_no);
    bw_bits(w, block_size - 1, 8);
    if (sr_code == 13) bw_bits(w, rate, 16);
    bw_align(w);
    uint8_t c8 = crc8_bytes(w->buf + start, w->len - start);
    bw_byte(w, corrupt_crc ? (uint8_t)(c8 ^ 0xFF) : c8);
}

static void flac_end_frame(struct bw *w) {
    bw_align(w);
    bw_byte(w, 0);
    bw_byte(w, 0); // CRC-16 placeholder (decoder reads/consumes)
}

static void flac_sub_constant(struct bw *w, int64_t val, uint32_t bps) {
    bw_bits(w, 0, 1); // pad
    bw_bits(w, 0, 6); // CONSTANT
    bw_bits(w, 0, 1); // no wasted
    bw_sbits(w, val, (int)bps);
}

static void flac_sub_verbatim(struct bw *w, const int64_t *s, uint32_t n, uint32_t bps) {
    bw_bits(w, 0, 1);
    bw_bits(w, 1, 6); // VERBATIM
    bw_bits(w, 0, 1);
    for (uint32_t i = 0; i < n; i++) bw_sbits(w, s[i], (int)bps);
}

static void flac_sub_fixed(struct bw *w, const int64_t *s, uint32_t n, uint32_t bps,
                           uint32_t order, int method, int k) {
    bw_bits(w, 0, 1);
    bw_bits(w, 8 + order, 6);
    bw_bits(w, 0, 1);
    for (uint32_t i = 0; i < order; i++) bw_sbits(w, s[i], (int)bps);
    int64_t res[512];
    for (uint32_t i = order; i < n; i++) {
        int64_t p = 0;
        switch (order) {
        case 0: p = 0; break;
        case 1: p = s[i - 1]; break;
        case 2: p = 2 * s[i - 1] - s[i - 2]; break;
        case 3: p = 3 * s[i - 1] - 3 * s[i - 2] + s[i - 3]; break;
        case 4: p = 4 * s[i - 1] - 6 * s[i - 2] + 4 * s[i - 3] - s[i - 4]; break;
        }
        res[i - order] = s[i] - p;
    }
    bw_write_rice_residuals(w, res, n - order, method, k);
}

static void flac_sub_lpc(struct bw *w, const int64_t *s, uint32_t n, uint32_t bps,
                         uint32_t order, int prec, int shift, const int64_t *coef, int k) {
    bw_bits(w, 0, 1);
    bw_bits(w, 32 + (order - 1), 6);
    bw_bits(w, 0, 1);
    for (uint32_t i = 0; i < order; i++) bw_sbits(w, s[i], (int)bps);
    bw_bits(w, (uint64_t)(prec - 1), 4);
    bw_sbits(w, shift, 5);
    for (uint32_t j = 0; j < order; j++) bw_sbits(w, coef[j], prec);
    int64_t res[512];
    for (uint32_t i = order; i < n; i++) {
        int64_t sum = 0;
        for (uint32_t j = 0; j < order; j++) sum += coef[j] * s[i - 1 - j];
        res[i - order] = s[i] - (sum >> shift);
    }
    bw_write_rice_residuals(w, res, n - order, 0, k);
}

// ---- Test routines ----

static void test_wav_formats(void) {
    char p[256];
    const uint32_t frames = 2000;
    struct sm_file_info info;
    struct sm_file *f = NULL;

    // 1. 16-bit PCM stereo 44.1 kHz
    int16_t pcm16[frames * 2];
    for (uint32_t i = 0; i < frames; i++) {
        pcm16[i * 2] = (int16_t)(16384.0 * sin(2.0 * M_PI * 440.0 * i / 44100.0));
        pcm16[i * 2 + 1] = (int16_t)(8192.0 * cos(2.0 * M_PI * 880.0 * i / 44100.0));
    }
    make_tmp(p, sizeof p, "t16.wav");
    write_wav_pcm(p, 44100, 2, 16, (const uint8_t *)pcm16, sizeof pcm16, false, false, 0);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.format == 0x6C70636Du);
    CHECK(info.rate == 44100.0 && info.channels == 2 && info.bits == 16 && info.frames == frames);
    float out[frames * 2];
    CHECK(sm_file_read(f, out, frames * 2) == frames);
    for (uint32_t i = 0; i < frames * 2; i++) {
        CHECK(out[i] == (float)pcm16[i] / 32768.0f);
    }
    CHECK(sm_file_read(f, out, 64) == 0);
    // Exact seek
    CHECK(sm_file_seek(f, 777) == 0);
    float part[200];
    CHECK(sm_file_read(f, part, 200) == 100);
    for (uint32_t i = 0; i < 200; i++) {
        CHECK(part[i] == out[777 * 2 + i]);
    }
    sm_file_close(f);

    // 2. 8-bit unsigned PCM mono 44.1 kHz
    uint8_t pcm8[256];
    for (uint32_t i = 0; i < 256; i++) pcm8[i] = (uint8_t)i;
    make_tmp(p, sizeof p, "t8m.wav");
    write_wav_pcm(p, 44100, 1, 8, pcm8, sizeof pcm8, false, false, 0);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.channels == 1 && info.bits == 8 && info.frames == 256);
    float out8[256 * 2];
    CHECK(sm_file_read(f, out8, 256 * 2) == 256);
    for (uint32_t i = 0; i < 256; i++) {
        float exp = ((float)pcm8[i] - 128.0f) / 128.0f;
        CHECK(out8[i * 2] == exp && out8[i * 2 + 1] == exp);
    }
    sm_file_close(f);

    // 3. 24-bit PCM stereo (WAVE_FORMAT_EXTENSIBLE)
    uint8_t pcm24[100 * 2 * 3];
    int32_t ref24[100 * 2];
    for (uint32_t i = 0; i < 200; i++) {
        int32_t v = (int32_t)((int32_t)(i - 100) * 50000);
        ref24[i] = v;
        pcm24[i * 3] = (uint8_t)v;
        pcm24[i * 3 + 1] = (uint8_t)(v >> 8);
        pcm24[i * 3 + 2] = (uint8_t)(v >> 16);
    }
    make_tmp(p, sizeof p, "t24e.wav");
    write_wav_pcm(p, 44100, 2, 24, pcm24, sizeof pcm24, false, true, 0x3);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.format == 0x6C70636Du && info.bits == 24 && info.frames == 100);
    float out24[200];
    CHECK(sm_file_read(f, out24, 200) == 100);
    for (uint32_t i = 0; i < 200; i++) {
        CHECK(fabsf(out24[i] - (float)ref24[i] / 8388608.0f) < 1e-6f);
    }
    sm_file_close(f);

    // 4. 32-bit signed PCM stereo
    int32_t pcm32[64 * 2];
    for (uint32_t i = 0; i < 128; i++) pcm32[i] = (int32_t)le32_u((i - 64) * 16777216u);
    make_tmp(p, sizeof p, "t32s.wav");
    write_wav_pcm(p, 44100, 2, 32, (const uint8_t *)pcm32, sizeof pcm32, false, false, 0);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.bits == 32 && info.frames == 64);
    float out32[128];
    CHECK(sm_file_read(f, out32, 128) == 64);
    for (uint32_t i = 0; i < 128; i++) {
        CHECK(fabsf(out32[i] - (float)((double)pcm32[i] / 2147483648.0)) < 1e-6f);
    }
    sm_file_close(f);

    // 5. 32-bit IEEE float stereo 48 kHz -> 44.1 kHz resampling + exact bit-for-bit seek
    const uint32_t n48 = 9600; // 200 ms at 48 kHz
    float f48[n48 * 2];
    for (uint32_t i = 0; i < n48; i++) {
        f48[i * 2] = 0.5f * sinf((float)(2.0 * M_PI * 1000.0 * i / 48000.0));
        f48[i * 2 + 1] = -0.3f * sinf((float)(2.0 * M_PI * 440.0 * i / 48000.0));
    }
    make_tmp(p, sizeof p, "t48f.wav");
    write_wav_pcm(p, 48000, 2, 32, (const uint8_t *)f48, sizeof f48, true, false, 0);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.format == 0x6C70636Du && info.rate == 48000.0 && info.bits == 32);
    CHECK(info.frames >= 8820 && info.frames <= 8821);
    float *seq = calloc(info.frames * 2, sizeof(float));
    CHECK(seq != NULL);
    int64_t total = 0;
    while (total < (int64_t)info.frames) {
        int64_t got = sm_file_read(f, seq + total * 2, 1024);
        CHECK(got > 0);
        total += got;
    }
    CHECK((uint64_t)total == info.frames);
    // Verify resampled sine wave matches expected 1000 Hz / -440 Hz in interior.
    double max_err = 0.0;
    for (uint32_t i = 200; i < info.frames - 200; i++) {
        double t = (double)i / 44100.0;
        double el = 0.5 * sin(2.0 * M_PI * 1000.0 * t);
        double er = -0.3 * sin(2.0 * M_PI * 440.0 * t);
        double dl = fabs((double)seq[i * 2] - el);
        double dr = fabs((double)seq[i * 2 + 1] - er);
        if (dl > max_err) max_err = dl;
        if (dr > max_err) max_err = dr;
    }
    CHECK(max_err < 0.005);
    // Verify exact bit-for-bit deterministic seeking across random offsets.
    uint64_t positions[] = {0, 1, 17, 441, 1234, 4410, 8000, info.frames - 10};
    for (size_t k = 0; k < sizeof(positions) / sizeof(positions[0]); k++) {
        uint64_t at = positions[k];
        CHECK(sm_file_seek(f, at) == 0);
        float chk[400];
        int64_t got = sm_file_read(f, chk, 400);
        int64_t want = (info.frames - at < 200) ? (int64_t)(info.frames - at) : 200;
        CHECK(got == want);
        CHECK(memcmp(chk, seq + at * 2, (size_t)got * 8) == 0);
    }
    free(seq);
    sm_file_close(f);

    // 6. 5.1 WAVE_FORMAT_EXTENSIBLE downmix
    float s51[100 * 6];
    memset(s51, 0, sizeof s51);
    for (uint32_t i = 0; i < 100; i++) s51[i * 6 + 2] = 0.5f; // Center only
    make_tmp(p, sizeof p, "t51.wav");
    write_wav_pcm(p, 44100, 6, 32, (const uint8_t *)s51, sizeof s51, true, true, 0x3F);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    float o51[200];
    CHECK(sm_file_read(f, o51, 200) == 100);
    CHECK(fabsf(o51[0] - 0.146447f) < 0.0005f && fabsf(o51[1] - 0.146447f) < 0.0005f);
    sm_file_close(f);

    printf("  WAV tests passed\n");
}

static void test_flac_formats(void) {
    char p[256];
    struct sm_file_info info;
    struct sm_file *f = NULL;

    const uint32_t B = 64;
    const uint32_t nframes = 5; // 5 * 64 = 320 samples
    const uint32_t total = B * nframes;

    int64_t ref_l[total], ref_r[total];
    for (uint32_t i = 0; i < total; i++) {
        ref_l[i] = (int64_t)(8000.0 * sin(2.0 * M_PI * 440.0 * i / 44100.0));
        ref_r[i] = (int64_t)(4000.0 * cos(2.0 * M_PI * 660.0 * i / 44100.0));
    }

    // Build a multi-frame FLAC exercising:
    // frame 0: independent stereo, CONSTANT + VERBATIM
    // frame 1: mid-side stereo, FIXED order 1 + FIXED order 2 (Rice)
    // frame 2: left-side stereo, FIXED order 3 + FIXED order 4 (Rice2)
    // frame 3: right-side stereo, LPC order 2 + FIXED order 0
    // frame 4: independent stereo, VERBATIM + LPC order 1
    // First fix ref_l/ref_r frame 0 left to constant so encoder/decoder match.
    for (uint32_t i = 0; i < B; i++) ref_l[i] = 1234;

    struct bw w;
    bw_init(&w);
    flac_write_header(&w, B, 44100, 2, 16, total, false, 0, 0, 0);

    // Frame 0: independent (ch_assign=1)
    flac_begin_frame(&w, B, 44100, 1, 16, 0, false);
    flac_sub_constant(&w, 1234, 16);
    flac_sub_verbatim(&w, ref_r, B, 16);
    flac_end_frame(&w);

    // Frame 1: mid-side (ch_assign=10)
    int64_t mid[B], side[B];
    for (uint32_t i = 0; i < B; i++) {
        int64_t l = ref_l[B + i], r = ref_r[B + i];
        mid[i] = (l + r) >> 1;
        side[i] = l - r;
    }
    flac_begin_frame(&w, B, 44100, 10, 16, 1, false);
    flac_sub_fixed(&w, mid, B, 16, 1, 0, 6);
    flac_sub_fixed(&w, side, B, 17, 2, 0, 6);
    flac_end_frame(&w);

    // Frame 2: left-side (ch_assign=8), FIXED 3 + FIXED 4, Rice2
    for (uint32_t i = 0; i < B; i++) {
        side[i] = ref_l[2 * B + i] - ref_r[2 * B + i];
    }
    flac_begin_frame(&w, B, 44100, 8, 16, 2, false);
    flac_sub_fixed(&w, ref_l + 2 * B, B, 16, 3, 1, 5);
    flac_sub_fixed(&w, side, B, 17, 4, 1, 5);
    flac_end_frame(&w);

    // Frame 3: right-side (ch_assign=9), LPC order 2 + FIXED 0
    for (uint32_t i = 0; i < B; i++) {
        side[i] = ref_l[3 * B + i] - ref_r[3 * B + i];
    }
    int64_t coef2[2] = { 2, -1 }; // shift 0
    flac_begin_frame(&w, B, 44100, 9, 16, 3, false);
    flac_sub_lpc(&w, side, B, 17, 2, 6, 0, coef2, 6);
    flac_sub_fixed(&w, ref_r + 3 * B, B, 16, 0, 0, 11);
    flac_end_frame(&w);

    // Frame 4: independent (ch_assign=1), VERBATIM + LPC order 1 with shift
    int64_t coef1[1] = { 15 }; // shift 4 -> ~0.9375 * x[-1]
    flac_begin_frame(&w, B, 44100, 1, 16, 4, false);
    flac_sub_verbatim(&w, ref_l + 4 * B, B, 16);
    flac_sub_lpc(&w, ref_r + 4 * B, B, 16, 1, 6, 4, coef1, 6);
    flac_end_frame(&w);

    make_tmp(p, sizeof p, "t_multi.flac");
    write_file(p, w.buf, w.len);
    bw_free(&w);

    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.format == 0x666C6163u);
    CHECK(info.rate == 44100.0 && info.channels == 2 && info.bits == 16 && info.frames == total);
    float out[total * 2];
    CHECK(sm_file_read(f, out, total * 2) == total);
    for (uint32_t i = 0; i < total; i++) {
        CHECK(out[i * 2] == (float)ref_l[i] / 32768.0f);
        CHECK(out[i * 2 + 1] == (float)ref_r[i] / 32768.0f);
    }
    CHECK(sm_file_read(f, out, 32) == 0);

    // Exact deterministic seek across all frames (backwards & forwards)
    uint64_t seeks[] = { 300, 130, 0, 200, 64, 191, 256, 319 };
    for (size_t k = 0; k < sizeof(seeks) / sizeof(seeks[0]); k++) {
        uint64_t at = seeks[k];
        CHECK(sm_file_seek(f, at) == 0);
        float part[64];
        int64_t got = sm_file_read(f, part, 64);
        int64_t want = (total - at < 32) ? (int64_t)(total - at) : 32;
        CHECK(got == want);
        CHECK(memcmp(part, out + at * 2, (size_t)got * 8) == 0);
    }
    sm_file_close(f);

    // 24-bit mono FLAC with SEEKTABLE at 48 kHz -> resampled + exact seek
    const uint32_t total24 = B * 4;
    int64_t m24[total24];
    for (uint32_t i = 0; i < total24; i++) {
        m24[i] = (int64_t)(1000000.0 * sin(2.0 * M_PI * 500.0 * i / 48000.0));
    }
    struct bw w2, f1_bw;
    bw_init(&w2);
    bw_init(&f1_bw);
    flac_begin_frame(&f1_bw, B, 48000, 0, 24, 0, false);
    flac_sub_verbatim(&f1_bw, m24, B, 24);
    flac_end_frame(&f1_bw);
    size_t sp_offset = f1_bw.len;
    bw_free(&f1_bw);

    flac_write_header(&w2, B, 48000, 1, 24, 0 /* streaming total=0 scan */, true, B, sp_offset, B);
    for (uint32_t fr = 0; fr < 4; fr++) {
        flac_begin_frame(&w2, B, 48000, 0, 24, fr, false);
        flac_sub_verbatim(&w2, m24 + fr * B, B, 24);
        flac_end_frame(&w2);
    }
    make_tmp(p, sizeof p, "t24_48.flac");
    write_file(p, w2.buf, w2.len);
    bw_free(&w2);

    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    CHECK(info.format == 0x666C6163u && info.rate == 48000.0 && info.channels == 1 && info.bits == 24);
    float *seq24 = calloc(info.frames * 2, sizeof(float));
    CHECK(sm_file_read(f, seq24, info.frames * 2) == (int64_t)info.frames);
    // Check mono doubled & exact seek
    for (uint32_t i = 0; i < info.frames; i++) {
        CHECK(seq24[i * 2] == seq24[i * 2 + 1]);
    }
    CHECK(sm_file_seek(f, 80) == 0);
    float p24[100];
    CHECK(sm_file_read(f, p24, 100) == 50);
    CHECK(memcmp(p24, seq24 + 80 * 2, 50 * 8) == 0);
    free(seq24);
    sm_file_close(f);

    // Corrupt header CRC-8 should fail cleanly on read
    struct bw wc;
    bw_init(&wc);
    flac_write_header(&wc, B, 44100, 1, 16, B, false, 0, 0, 0);
    flac_begin_frame(&wc, B, 44100, 0, 16, 0, true);
    flac_sub_constant(&wc, 0, 16);
    flac_end_frame(&wc);
    make_tmp(p, sizeof p, "t_badcrc.flac");
    write_file(p, wc.buf, wc.len);
    bw_free(&wc);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == 0);
    float badbuf[128];
    CHECK(sm_file_read(f, badbuf, 128) < 0);
    sm_file_close(f);

    printf("  FLAC tests passed\n");
}

static void test_unsupported_and_missing(void) {
    char p[256];
    struct sm_file_info info;
    struct sm_file *f = NULL;

    // Missing file -> SM_NO_ENTRY
    make_tmp(p, sizeof p, "does_not_exist.wav");
    unlink(p);
    CHECK(sm_file_open((const uint8_t *)p, strlen(p), &info, &f) == SM_NO_ENTRY);
    CHECK(f == NULL);

    // Empty file -> non-zero, not SM_NO_ENTRY
    make_tmp(p, sizeof p, "empty.wav");
    write_file(p, "", 0);
    int32_t rc = sm_file_open((const uint8_t *)p, strlen(p), &info, &f);
    CHECK(rc != 0 && rc != SM_NO_ENTRY);

    // Garbage / fake MP3
    make_tmp(p, sizeof p, "fake.mp3");
    const uint8_t mp3[] = "ID3\x03\x00\x00\x00\x00\x00\x10\x00\x00\x00\x00\x00\x00\xFF\xFB\x90\x00garbage";
    write_file(p, mp3, sizeof mp3);
    rc = sm_file_open((const uint8_t *)p, strlen(p), &info, &f);
    CHECK(rc != 0 && rc != SM_NO_ENTRY);

    // AIFF (unsupported on Linux spike)
    make_tmp(p, sizeof p, "fake.aiff");
    const uint8_t aiff[] = {
        'F','O','R','M', 0,0,0,0x20, 'A','I','F','F', 'C','O','M','M', 0,0,0,0x12, 0,0x02
    };
    write_file(p, aiff, sizeof aiff);
    rc = sm_file_open((const uint8_t *)p, strlen(p), &info, &f);
    CHECK(rc != 0 && rc != SM_NO_ENTRY);

    printf("  Unsupported/missing tests passed\n");
}

static void test_speaker(void) {
    struct sm_speaker *s = sm_speaker_new(4000);
    CHECK(s != NULL);
    struct sm_speaker_state st;

    float in[8000];
    for (int i = 0; i < 8000; i++) in[i] = 0.5f;
    CHECK(sm_speaker_write(s, in, 8000) == 4000);
    CHECK(sm_speaker_write(s, in, 2) == 0);

    // Paused initially -> silence
    float out[4000];
    sm_speaker_pull(s, out, 2000, 0);
    CHECK(out[0] == 0.0f && out[1999] == 0.0f);
    sm_speaker_state(s, 0, &st);
    CHECK(st.queued == 4000 && !st.playing);

    // Play -> fade in, then steady 0.5
    sm_speaker_play(s, true);
    sm_speaker_pull(s, out, 4000, 1000000000ull);
    CHECK(out[0] < 0.001f && out[3999] == 0.5f);

    // Volume ramp
    sm_speaker_volume(s, 0.25f);
    sm_speaker_pull(s, out, 4000, 2000000000ull);
    CHECK(fabsf(out[3999] - 0.125f) < 1e-5f);

    // Underrun counting
    sm_speaker_pull(s, out, 1000, 3000000000ull);
    sm_speaker_state(s, 4000000000ull, &st);
    CHECK(st.underruns == 1 && st.missing == 500);

    // Flush & unplug
    sm_speaker_flush(s);
    sm_speaker_state(s, 5000000000ull, &st);
    CHECK(st.heard == 0 && st.queued == 0);
    CHECK(sm_speaker_write(s, in, 2000) == 1000);
    sm_speaker_unplug(s);
    sm_speaker_state(s, 0, &st);
    CHECK(st.unplugged && !st.playing && st.queued == 1000);

    // PipeWire connect on headless box: must return honest non-zero error without crashing.
    int32_t conn = sm_speaker_connect(s);
    printf("  sm_speaker_connect returned %d (expected non-zero without PipeWire daemon, or 0 if running)\n", conn);
    if (conn != 0) {
        sm_speaker_state(s, 0, &st);
        CHECK(st.error != 0);
    }
    sm_speaker_free(s);
    printf("  Speaker tests passed\n");
}

static void test_tap(void) {
    struct sm_tap_state st;

    // Real PID -> honest unsupported
    struct sm_tap *real = sm_tap_new(1234, true);
    CHECK(real != NULL);
    sm_tap_state(real, &st);
    CHECK(!st.open && st.error == ENOSYS);
    sm_tap_free(real);

    // PID 0 -> in-memory ring buffer works for tests
    struct sm_tap *test = sm_tap_new(0, true);
    CHECK(test != NULL);
    float in[200];
    for (int i = 0; i < 200; i++) in[i] = (float)i * 0.001f;
    sm_tap_put(test, in, 200);
    sm_tap_state(test, &st);
    CHECK(!st.open && st.error == 0 && st.waiting == 100 && st.quiet_ms < 5000);
    float out[200];
    CHECK(sm_tap_read(test, out, 200) == 100);
    CHECK(memcmp(in, out, sizeof in) == 0);
    sm_tap_state(test, &st);
    CHECK(st.waiting == 0);
    sm_tap_free(test);
    printf("  Tap tests passed\n");
}

int main(void) {
    char tmp[] = "/tmp/blood-sound-linux-XXXXXX";
    CHECK(mkdtemp(tmp) != NULL);
    setenv("SOUND_TEST_DIR", tmp, 1);

    test_wav_formats();
    test_flac_formats();
    test_unsupported_and_missing();
    test_speaker();
    test_tap();

    // Clean temp files
    const char *files[] = {
        "t16.wav", "t8m.wav", "t24e.wav", "t32s.wav", "t48f.wav", "t51.wav",
        "t_multi.flac", "t24_48.flac", "t_badcrc.flac",
        "empty.wav", "fake.mp3", "fake.aiff"
    };
    for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        char p[256];
        snprintf(p, sizeof p, "%s/%s", tmp, files[i]);
        unlink(p);
    }
    rmdir(tmp);

    printf("ALL %d C CHECKS PASSED\n", checks);
    return 0;
}
