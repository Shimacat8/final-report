/* 合成撿金幣的音效 coin.wav：兩個很快往上跳的音（E6 → B6），約 45 毫秒。
 * 方波加正弦波，高音比較不刺耳；峰值 0.25，和其他音效一樣大聲。
 * 在目前的資料夾輸出 coin.wav，再複製到 assets/sounds/。遊戲本身不需要這支程式。
 * 編譯：gcc -std=c11 -O2 tools/make_coin.c -o make_coin -lm */
#include <math.h>
#include <stdio.h>

#define RATE 44100
#define PI   3.14159265358979f

int main(void)
{
    const float first = 1318.5f, second = 1975.5f;     /* E6、B6 */
    const float split = 0.012f, total = 0.045f;
    const int n = (int)(total * RATE);
    short data[RATE];
    float phase = 0.0f;

    for (int i = 0; i < n; i++) {
        float t = (float)i / RATE;
        float f = t < split ? first : second;
        phase += f / RATE;
        float p = phase - floorf(phase);
        float x = 0.55f * (p < 0.5f ? 1.0f : -1.0f) + 0.45f * sinf(2.0f * PI * p);
        /* 起音 1 毫秒，第二個音開始後快速衰減；最後 3 毫秒淡出，避免喀聲 */
        float env = fminf(t / 0.001f, 1.0f);
        if (t >= split) env *= expf(-(t - split) * 55.0f);
        float tail = (total - t) / 0.003f;
        if (tail < 1.0f) env *= tail;
        data[i] = (short)lrintf(x * env * 0.25f * 32767.0f);
    }

    FILE *f = fopen("coin.wav", "wb");
    if (!f) return 1;
    int bytes = n * 2;
    int header[] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00010001, RATE, RATE * 2, 0x00100002,
                     0x61746164, bytes };
    fwrite(header, 4, 11, f);
    fwrite(data, 2, (size_t)n, f);
    fclose(f);
    printf("coin.wav: %d samples (%.0f ms)\n", n, 1000.0f * (float)n / RATE);
    return 0;
}
