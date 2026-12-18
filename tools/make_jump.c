/* 合成跳躍的音效 jump.wav：一聲短促的「督」，G4（約 392 Hz），約 60 毫秒。
 * 開頭 10 毫秒音高從稍高滑到 G4，聽起來有「ㄉ」的起音；三角波加一點方波，筆電喇叭也聽得清楚。
 * 峰值 0.25，和其他音效一樣大聲。在目前的資料夾輸出 jump.wav，再複製到 assets/sounds/。
 * 編譯：gcc -std=c11 -O2 tools/make_jump.c -o make_jump -lm */
#include <math.h>
#include <stdio.h>

#define RATE 44100

int main(void)
{
    const float pitch = 392.0f, total = 0.060f;
    const int n = (int)(total * RATE);
    short data[RATE];
    float phase = 0.0f;

    for (int i = 0; i < n; i++) {
        float t = (float)i / RATE;
        float f = pitch * (1.0f + 0.25f * expf(-t / 0.004f));   /* 起音時稍高，很快落到 G4 */
        phase += f / RATE;
        float p = phase - floorf(phase);
        float tri = 4.0f * fabsf(p - 0.5f) - 1.0f;
        float sq = p < 0.5f ? 1.0f : -1.0f;
        float x = 0.8f * tri + 0.2f * sq;
        /* 起音 1 毫秒，之後衰減；最後 5 毫秒淡出，避免喀聲 */
        float env = fminf(t / 0.001f, 1.0f) * expf(-t * 20.0f);
        float tail = (total - t) / 0.005f;
        if (tail < 1.0f) env *= tail;
        data[i] = (short)lrintf(x * env * 0.265f * 32767.0f);
    }

    FILE *f = fopen("jump.wav", "wb");
    if (!f) return 1;
    int bytes = n * 2;
    int header[] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001, RATE, RATE * 2, 0x00100002,
                     0x61746164, bytes };
    fwrite(header, 4, 11, f);
    fwrite(data, 2, (size_t)n, f);
    fclose(f);
    printf("jump.wav: %d samples (%.0f ms)\n", n, 1000.0f * (float)n / RATE);
    return 0;
}
