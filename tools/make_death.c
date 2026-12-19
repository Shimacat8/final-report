/* 合成遊戲結束的音效 death.wav：短促的兩聲方波「嗶–嘟」，第二聲低八度、音高往下掉，
 * 類似小恐龍遊戲撞到時的感覺（自己合成，沒有用原遊戲的音檔），約 0.25 秒。
 * 方波一直是滿的，聽起來比較大聲，所以峰值只有 0.18，平均音量和其他音效差不多。在目前的資料夾輸出 death.wav，再複製到 assets/sounds/。
 * 編譯：gcc -std=c11 -O2 tools/make_death.c -o make_death -lm */
#include <math.h>
#include <stdio.h>

#define RATE 44100

/* 一聲方波，從 start 秒開始，len 秒長；音高從 f0 線性滑到 f1 */
static void tone(float *out, float start, float len, float f0, float f1, float amp)
{
    int a = (int)(start * RATE), n = (int)(len * RATE);
    float phase = 0.0f;
    for (int i = 0; i < n; i++) {
        float t = (float)i / RATE;
        phase += (f0 + (f1 - f0) * t / len) / RATE;
        float x = phase - floorf(phase) < 0.5f ? 1.0f : -1.0f;
        float env = fminf(t / 0.002f, 1.0f) * fminf((len - t) / 0.006f, 1.0f);   /* 頭尾淡入淡出，避免喀聲 */
        out[a + i] += x * env * amp;
    }
}

int main(void)
{
    const float total = 0.25f;
    const int n = (int)(total * RATE);
    static float mix[RATE];
    short data[RATE];

    tone(mix, 0.000f, 0.070f, 330.0f, 320.0f, 1.0f);    /* 嗶：E4 */
    tone(mix, 0.085f, 0.165f, 165.0f, 140.0f, 0.9f);    /* 嘟：低八度，往下掉 */

    /* 一階低通，把方波的尖銳高頻修圓一點 */
    float lp = 0.0f, k = 1.0f - expf(-2.0f * 3.14159265f * 3000.0f / RATE);
    for (int i = 0; i < n; i++) {
        lp += k * (mix[i] - lp);
        data[i] = (short)lrintf(lp * 0.18f * 32767.0f);
    }

    FILE *f = fopen("death.wav", "wb");
    if (!f) return 1;
    int bytes = n * 2;
    int header[] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001, RATE, RATE * 2, 0x00100002,
                     0x61746164, bytes };
    fwrite(header, 4, 11, f);
    fwrite(data, 2, (size_t)n, f);
    fclose(f);
    printf("death.wav: %d samples (%.0f ms)\n", n, 1000.0f * (float)n / RATE);
    return 0;
}
