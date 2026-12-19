/* 合成石頭碎裂的音效：wall_break.wav（破牆）與 knock.wav（C 衝刺撞飛障礙）。
 * 聲音偏低、圓，像一聲「啵」，由三部分組成：
 *   1. 低沉的悶響（往下掉的正弦波），是聲音的主體。
 *   2. 一團中低頻的雜訊，很快衰減，讓它聽起來是石頭而不是鼓。
 *   3. 少量很短的碎屑（雜訊顆粒），頻率也壓低，只留一點碎石的感覺。
 * 破牆比較重、比較長；撞飛障礙可能連續觸發，所以短而輕。亂數種子固定，每次產生的檔案都一樣。
 * 在目前的資料夾輸出兩個檔案，再複製到 assets/sounds/。
 * 編譯：gcc -std=c11 -O2 tools/make_stone.c -o make_stone -lm */
#include <math.h>
#include <stdio.h>
#include <string.h>

#define RATE 44100
#define PI   3.14159265f

static unsigned seed;
static float rnd(void) { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; }
static float noise(void) { return 2.0f * rnd() - 1.0f; }

/* 狀態變數濾波器的帶通 */
typedef struct { float low, band; } Svf;
static float bandpass(Svf *s, float in, float center, float q)
{
    float f = 2.0f * sinf(PI * center / RATE);
    s->low += f * s->band;
    float high = in - s->low - q * s->band;
    s->band += f * high;
    return s->band;
}

typedef struct {
    const char *file;
    float length;       /* 秒 */
    float thump;        /* 悶響的音量 */
    float thump_hi;     /* 悶響開始的音高，很快掉到 thump_lo */
    float thump_lo;
    float thump_decay;  /* 悶響衰減的時間常數（秒） */
    float body_decay;   /* 雜訊主體衰減的時間常數（秒） */
    float body_center;  /* 雜訊主體的中心頻率 */
    int   grains;       /* 碎屑的數量 */
    float grain_lo;     /* 碎屑的頻率範圍 */
    float grain_hi;
    float rms;          /* 最後的平均音量 */
    unsigned seed;
} Stone;

static void make(const Stone *s)
{
    static float out[RATE];
    int n = (int)(s->length * RATE);
    memset(out, 0, sizeof out);
    seed = s->seed;

    /* 1. 悶響 */
    float ph = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / RATE;
        ph += (s->thump_lo + (s->thump_hi - s->thump_lo) * expf(-t * 30.0f)) / RATE;
        float env = fminf(t / 0.003f, 1.0f) * expf(-t / s->thump_decay);
        out[i] += sinf(2.0f * PI * ph) * env * s->thump;
    }

    /* 2. 碎裂的主體 */
    Svf body = { 0 }, body2 = { 0 };
    for (int i = 0; i < n; i++) {
        float t = (float)i / RATE;
        float x = noise();
        float v = bandpass(&body, x, s->body_center, 0.7f) * 0.6f + bandpass(&body2, x, s->body_center * 2.0f, 1.2f) * 0.2f;
        float env = fminf(t / 0.002f, 1.0f) * expf(-t / s->body_decay);
        out[i] += v * env;
    }

    /* 3. 碎屑：越前面越密，越後面越小聲 */
    for (int g = 0; g < s->grains; g++) {
        float u = rnd();
        float start = s->length * 0.75f * u * u;
        float len = 0.003f + 0.009f * rnd();
        float center = s->grain_lo + (s->grain_hi - s->grain_lo) * rnd();
        float amp = (0.35f + 0.65f * rnd()) * expf(-start / (s->length * 0.35f));
        Svf f = { 0 };
        int a = (int)(start * RATE), m = (int)(len * RATE);
        for (int i = 0; i < m && a + i < n; i++) {
            float k = (float)i / (float)m;
            float env = sinf(PI * k) * (1.0f - k);
            out[a + i] += bandpass(&f, noise(), center, 0.6f) * env * amp * 0.8f;
        }
    }

    /* 結尾 5 毫秒淡出，調到指定的平均音量，再用 tanh 柔和限幅在 0.5 以內：
     * 開頭的重擊被壓扁一點，碎裂的部分相對變大聲，也多一點顆粒感 */
    for (int i = 0; i < n; i++) {
        float tail = (float)(n - i) / (0.005f * RATE);
        if (tail < 1.0f) out[i] *= tail;
    }
    double e = 0.0;
    for (int i = 0; i < n; i++) e += out[i] * out[i];
    float gain = s->rms / sqrtf((float)(e / n));

    short data[RATE];
    for (int i = 0; i < n; i++) data[i] = (short)lrintf(0.5f * tanhf(out[i] * gain / 0.5f) * 32767.0f);
    FILE *f = fopen(s->file, "wb");
    if (!f) return;
    int bytes = n * 2;
    int header[] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001, RATE, RATE * 2, 0x00100002,
                     0x61746164, bytes };
    fwrite(header, 4, 11, f);
    fwrite(data, 2, (size_t)n, f);
    fclose(f);
    printf("%s: %.0f ms\n", s->file, 1000.0f * s->length);
}

int main(void)
{
    /*                            檔名              長度   悶響  起音    落到    衰減    雜訊衰減 雜訊頻率 碎屑 碎屑頻率      音量   種子 */
    static const Stone wall  = { "wall_break.wav", 0.22f, 1.0f, 150.0f,  60.0f, 0.070f, 0.045f, 350.0f, 18, 500.0f, 1500.0f, 0.15f, 7u };
    static const Stone knock = { "knock.wav",      0.12f, 1.0f, 190.0f,  85.0f, 0.040f, 0.030f, 450.0f,  8, 600.0f, 1800.0f, 0.12f, 11u };
    make(&wall);
    make(&knock);
    return 0;
}
