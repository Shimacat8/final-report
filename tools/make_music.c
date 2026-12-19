/* 合成背景音樂：140 BPM 輕快電子樂，32 小節（約 55 秒），頭尾無縫循環。
 * 全部用程式合成，不使用外部素材。在目前的資料夾輸出 music.ogg（Vorbis）與 music.wav（檢查用），
 * 再把 music.ogg 複製到 assets/sounds/。遊戲本身不需要這支程式。
 * 需要 libvorbis：pacman -S mingw-w64-ucrt-x86_64-libvorbis
 * 編譯：gcc -std=c11 -O2 tools/make_music.c -o make_music -static -lvorbisenc -lvorbis -logg -lm */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vorbis/vorbisenc.h>

#define RATE      44100
#define BEAT      18900                 /* 60 / 140 * 44100 */
#define STEP      (BEAT / 4)            /* 16 分音符 */
#define BAR       (BEAT * 4)
#define BARS      32
#define N         (BAR * BARS)
#define PI        3.14159265358979f

static float drums[2][N], side[2][N], melo[2][N];
static float duck[N];                   /* 大鼓的 sidechain，1 是不壓 */

static float midi_hz(int m) { return 440.0f * powf(2.0f, (float)(m - 69) / 12.0f); }

static unsigned rng = 12345u;
static float noise(void) { rng = rng * 1664525u + 1013904223u; return (float)(rng >> 8) / 8388608.0f - 1.0f; }

static void put(float bus[2][N], long i, float v, float pan)   /* pan -1 左、1 右 */
{
    long k = ((i % N) + N) % N;     /* 尾巴繞回開頭，循環才不會斷 */
    bus[0][k] += v * (1.0f - pan) * 0.5f * 1.414f;
    bus[1][k] += v * (1.0f + pan) * 0.5f * 1.414f;
}

/* ---- 鼓 ---- */
static void kick(long at)
{
    float ph = 0.0f;
    for (long i = 0; i < 12000; i++) {
        float t = (float)i / RATE;
        float f = 48.0f + 110.0f * expf(-t * 30.0f);
        ph += 2.0f * PI * f / RATE;
        float v = sinf(ph) * expf(-t * 9.0f);
        if (i < 60) v += noise() * 0.4f * (1.0f - (float)i / 60.0f);   /* 起音的咔 */
        put(drums, at + i, v * 0.95f, 0.0f);
    }
    for (long i = 0; i < BEAT; i++) {
        long k = (at + i) % N;
        float t = (float)i / RATE;
        float d = 1.0f - 0.65f * expf(-t / 0.09f);
        if (d < duck[k]) duck[k] = d;
    }
}

static void snare(long at, float amp)
{
    float prev = 0.0f, ph = 0.0f;
    for (long i = 0; i < 9000; i++) {
        float t = (float)i / RATE;
        float n = noise(), hp = n - prev; prev = n;
        ph += 2.0f * PI * 190.0f / RATE;
        float v = hp * 0.55f * expf(-t * 18.0f) + sinf(ph) * 0.35f * expf(-t * 30.0f);
        put(drums, at + i, v * amp, 0.05f);
    }
}

static void hat(long at, float amp, float decay, float pan)
{
    float prev = 0.0f, prev2 = 0.0f;
    long len = (long)(decay * 6.0f * RATE);
    for (long i = 0; i < len; i++) {
        float t = (float)i / RATE;
        float n = noise(), hp = n - 2.0f * prev + prev2; prev2 = prev; prev = n;
        put(drums, at + i, hp * 0.25f * amp * expf(-t / decay), pan);
    }
}

/* ---- 音色 ---- */
static float saw(float ph) { return 2.0f * (ph - floorf(ph)) - 1.0f; }
static float square(float ph, float duty) { return ph - floorf(ph) < duty ? 1.0f : -1.0f; }

/* 貝斯：鋸齒波加一階低通，濾波器隨時間關起來，聽起來有彈性 */
static void bass(long at, long len, int note, float amp)
{
    float f = midi_hz(note), ph = 0.0f, lp = 0.0f;
    for (long i = 0; i < len + 800; i++) {
        float t = (float)i / RATE;
        float cut = 300.0f + 2200.0f * expf(-t * 14.0f);
        float a = 1.0f - expf(-2.0f * PI * cut / RATE);
        ph += f / RATE;
        float x = saw(ph) * 0.7f + square(ph * 0.5f, 0.5f) * 0.3f;   /* 加一點低八度方波，比較厚 */
        lp += a * (x - lp);
        float env = i < 80 ? (float)i / 80.0f : 1.0f;
        if (i > len) env *= 1.0f - (float)(i - len) / 800.0f;
        put(side, at + i, lp * env * amp, 0.0f);
    }
}

/* 和弦墊底：每個音兩條微微走音的鋸齒波，低通後很小聲 */
static void pad(long at, long len, const int *notes, int count, float amp)
{
    for (int n = 0; n < count; n++) {
        float f = midi_hz(notes[n]);
        float ph1 = 0.13f * (float)n, ph2 = 0.57f * (float)n, lp = 0.0f;
        float a = 1.0f - expf(-2.0f * PI * 1400.0f / RATE);
        long rel = 4000;
        for (long i = 0; i < len + rel; i++) {
            ph1 += f * 1.003f / RATE;
            ph2 += f * 0.997f / RATE;
            lp += a * ((saw(ph1) + saw(ph2)) * 0.5f - lp);
            float env = fminf((float)i / 2500.0f, 1.0f);
            if (i > len) env *= 1.0f - (float)(i - len) / (float)rel;
            put(side, at + i, lp * env * amp, n == 0 ? -0.4f : n == 1 ? 0.4f : 0.0f);
        }
    }
}

/* 琶音：25% 方波，短促，左右交替 */
static void pluck(long at, int note, float amp, float pan)
{
    float f = midi_hz(note), ph = 0.0f;
    for (long i = 0; i < 5000; i++) {
        float t = (float)i / RATE;
        ph += f / RATE;
        float env = (i < 40 ? (float)i / 40.0f : 1.0f) * expf(-t * 22.0f);
        put(melo, at + i, square(ph, 0.25f) * env * amp, pan);
    }
}

/* 主旋律：50% 方波加上慢慢出現的顫音 */
static void lead(long at, long len, int note, float amp, float pan)
{
    float f = midi_hz(note), ph = 0.0f;
    long rel = 1500;
    for (long i = 0; i < len + rel; i++) {
        float t = (float)i / RATE;
        float vib = 1.0f + 0.006f * sinf(2.0f * PI * 5.5f * t) * fminf(t / 0.25f, 1.0f);
        ph += f * vib / RATE;
        float x = square(ph, 0.5f) * 0.6f + square(ph * 2.0f, 0.5f) * 0.15f;
        float env = (i < 120 ? (float)i / 120.0f : 1.0f) * (0.75f + 0.25f * expf(-t * 6.0f));
        if (i > len) env *= 1.0f - (float)(i - len) / (float)rel;
        put(melo, at + i, x * env * amp, pan);
    }
}

/* ---- 樂譜 ---- */
typedef struct { int root; int tones[3]; } Chord;
static const Chord AM = { 45, { 57, 60, 64 } }, FM = { 41, { 53, 57, 60 } }, CM = { 48, { 55, 60, 64 } },
                   GM = { 43, { 55, 59, 62 } }, EM = { 40, { 55, 59, 64 } };

/* 旋律：每小節 8 個八分音符，0 休止，-1 延長前一個音 */
#define H -1
static const int MELODY[8][8] = {
    { 76, 0, 76, 74, 72, 0, 69, 0 },
    { 72, H, 74, H, 76, H, 72, H },
    { 79, 0, 76, 0, 79, 81, 79, 76 },
    { 74, H, H, H, 71, H, 74, H },
    { 76, 0, 76, 74, 72, 0, 69, 72 },
    { 81, H, 79, H, 77, H, 76, H },
    { 79, 0, 76, 0, 72, 0, 76, 79 },
    { 74, H, H, H, H, H, 0, 0 },
};
/* 間奏的旋律，配 F G Em Am */
static const int BRIDGE[8][8] = {
    { 72, H, H, 74, 76, H, 77, H },
    { 74, H, H, H, 71, H, H, H },
    { 71, H, H, 72, 74, H, 76, H },
    { 72, H, H, H, H, H, 0, 0 },
    { 72, H, H, 74, 76, H, 77, H },
    { 79, H, H, H, 74, H, 76, 77 },
    { 79, H, 76, H, 71, H, 74, H },
    { 76, H, H, H, H, H, H, H },
};

static void play_melody(int bar0, const int (*m)[8], float amp, int transpose, float pan)
{
    for (int b = 0; b < 8; b++) {
        for (int s = 0; s < 8; s++) {
            int note = m[b][s];
            if (note <= 0) continue;
            int len = 1;
            for (int k = s + 1; k < 8 && m[b][k] == H; k++) len++;
            /* 跨小節的延長 */
            if (s + len == 8 && b + 1 < 8)
                for (int k = 0; k < 8 && m[b + 1][k] == H; k++) len++;
            long at = (long)(bar0 + b) * BAR + (long)s * STEP * 2;
            lead(at, (long)len * STEP * 2 - 600, note + transpose, amp, pan);
        }
    }
}

int main(void)
{
    const Chord *verse[4] = { &AM, &FM, &CM, &GM };
    const Chord *bridge[4] = { &FM, &GM, &EM, &AM };
    for (long i = 0; i < N; i++) duck[i] = 1.0f;

    for (int bar = 0; bar < BARS; bar++) {
        int section = bar / 8;                  /* 0 前奏 1 主旋律 2 間奏 3 主旋律加和聲 */
        int in = bar % 8;
        const Chord *c = section == 2 ? bridge[in % 4] : verse[in % 4];
        long b0 = (long)bar * BAR;
        bool breakdown = section == 2 && in < 4;

        /* 鼓：四拍大鼓，二四拍小鼓，反拍開放鈸，十六分音符的閉合鈸 */
        for (int beat = 0; beat < 4; beat++) {
            long at = b0 + (long)beat * BEAT;
            if (!breakdown) kick(at);
            if (!breakdown && (beat == 1 || beat == 3)) snare(at, 0.55f);
            hat(at + BEAT / 2, breakdown ? 0.7f : 1.0f, 0.045f, 0.3f);
            for (int s = 0; s < 4; s++) {
                if (s == 2) continue;
                hat(at + (long)s * STEP, (s == 0 ? 0.5f : 0.35f) * (breakdown ? 0.6f : 1.0f), 0.012f, -0.3f);
            }
        }
        /* 間奏最後一小節：小鼓越打越密、越來越大聲，接回主旋律 */
        if (section == 2 && in == 7) {
            for (int s = 0; s < 16; s++) snare(b0 + (long)s * STEP, 0.15f + 0.4f * (float)s / 15.0f);
        }
        if (section == 2 && in == 3) {
            for (int s = 8; s < 16; s += 2) snare(b0 + (long)s * STEP, 0.12f + 0.2f * (float)(s - 8) / 8.0f);
        }

        /* 貝斯：八分音符，根音與高八度交替；間奏前半只有長音 */
        if (breakdown) {
            bass(b0, BAR - 1000, c->root, 0.22f);
        } else {
            for (int e = 0; e < 8; e++) {
                int note = c->root + (e % 2 == 1 ? 12 : 0);
                bass(b0 + (long)e * STEP * 2, STEP * 2 - 900, note, 0.30f);
            }
        }

        pad(b0, BAR - 500, c->tones, 3, section == 0 ? 0.05f : 0.07f);

        /* 琶音：十六分音符，和弦音往上再往下 */
        static const int order[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
        for (int s = 0; s < 16; s++) {
            int k = order[s % 8];
            int note = c->tones[k % 3] + 12 * (k / 3) + 12;
            float amp = (s % 4 == 0 ? 0.13f : 0.09f) * (breakdown ? 1.25f : 1.0f);
            pluck(b0 + (long)s * STEP, note, amp, s % 2 == 0 ? -0.5f : 0.5f);
        }
    }

    play_melody(8, MELODY, 0.16f, 0, 0.1f);
    play_melody(16, BRIDGE, 0.15f, 0, 0.1f);
    play_melody(24, MELODY, 0.16f, 0, 0.15f);
    play_melody(24, MELODY, 0.07f, -12, -0.3f);      /* 低八度疊上去，比較飽滿 */

    /* 旋律和琶音加上左右交錯的回音（3 個十六分音符），一樣繞圈算兩次，循環接得起來 */
    {
        static float out[2][N];
        long delay = STEP * 3;
        memset(out, 0, sizeof out);
        for (int pass = 0; pass < 2; pass++) {
            for (long i = 0; i < N; i++) {
                long j = (i - delay + N) % N;
                float l = melo[0][i] + 0.35f * out[1][j];
                float r = melo[1][i] + 0.35f * out[0][j];
                out[0][i] = l;
                out[1][i] = r;
            }
        }
        for (long i = 0; i < N; i++) {
            melo[0][i] = melo[0][i] * 0.75f + out[0][i] * 0.25f;
            melo[1][i] = melo[1][i] * 0.75f + out[1][i] * 0.25f;
        }
    }

    /* 混音：貝斯和墊底跟著大鼓壓下去，最後柔和限幅並正規化 */
    static float mix[2][N];
    float peak = 0.0f;
    for (long i = 0; i < N; i++) {
        for (int ch = 0; ch < 2; ch++) {
            float v = drums[ch][i] * 0.8f + side[ch][i] * duck[i] + melo[ch][i];
            v = tanhf(v * 1.1f);
            mix[ch][i] = v;
            if (fabsf(v) > peak) peak = fabsf(v);
        }
    }
    float gain = 0.45f / peak;    /* 音效的峰值約 0.25，音樂不要蓋過音效 */
    for (long i = 0; i < N; i++) { mix[0][i] *= gain; mix[1][i] *= gain; }

    /* 檢查用的 WAV */
    FILE *w = fopen("music.wav", "wb");
    int data = N * 4;
    int hdr[] = { 0x46464952, 36 + data, 0x45564157, 0x20746d66, 16, 0x00020001, RATE, RATE * 4, 0x00100004,
                  0x61746164, data };
    fwrite(hdr, 4, 11, w);
    for (long i = 0; i < N; i++) {
        short s[2] = { (short)lrintf(mix[0][i] * 32767.0f), (short)lrintf(mix[1][i] * 32767.0f) };
        fwrite(s, 2, 2, w);
    }
    fclose(w);

    /* Vorbis 編碼 */
    FILE *f = fopen("music.ogg", "wb");
    vorbis_info vi; vorbis_info_init(&vi);
    if (vorbis_encode_init_vbr(&vi, 2, RATE, 0.3f) != 0) { fprintf(stderr, "encoder init failed\n"); return 1; }
    vorbis_comment vc; vorbis_comment_init(&vc);
    vorbis_comment_add_tag(&vc, "TITLE", "Forest Run");
    vorbis_dsp_state vd; vorbis_analysis_init(&vd, &vi);
    vorbis_block vb; vorbis_block_init(&vd, &vb);
    ogg_stream_state os; srand((unsigned)time(NULL)); ogg_stream_init(&os, 1);
    ogg_packet h1, h2, h3; ogg_page og;
    vorbis_analysis_headerout(&vd, &vc, &h1, &h2, &h3);
    ogg_stream_packetin(&os, &h1); ogg_stream_packetin(&os, &h2); ogg_stream_packetin(&os, &h3);
    while (ogg_stream_flush(&os, &og)) { fwrite(og.header, 1, og.header_len, f); fwrite(og.body, 1, og.body_len, f); }

    long pos = 0;
    int eos = 0;
    while (!eos) {
        long n = N - pos < 4096 ? N - pos : 4096;
        if (n == 0) {
            vorbis_analysis_wrote(&vd, 0);
        } else {
            float **buf = vorbis_analysis_buffer(&vd, (int)n);
            for (long i = 0; i < n; i++) { buf[0][i] = mix[0][pos + i]; buf[1][i] = mix[1][pos + i]; }
            vorbis_analysis_wrote(&vd, (int)n);
            pos += n;
        }
        while (vorbis_analysis_blockout(&vd, &vb) == 1) {
            vorbis_analysis(&vb, NULL);
            vorbis_bitrate_addblock(&vb);
            ogg_packet op;
            while (vorbis_bitrate_flushpacket(&vd, &op)) {
                ogg_stream_packetin(&os, &op);
                while (ogg_stream_pageout(&os, &og)) {
                    fwrite(og.header, 1, og.header_len, f); fwrite(og.body, 1, og.body_len, f);
                    if (ogg_page_eos(&og)) eos = 1;
                }
            }
        }
    }
    ogg_stream_clear(&os); vorbis_block_clear(&vb); vorbis_dsp_clear(&vd);
    vorbis_comment_clear(&vc); vorbis_info_clear(&vi);
    fclose(f);
    printf("samples %d (%.2f s), peak before gain %.3f\n", N, (float)N / RATE, peak);
    return 0;
}
