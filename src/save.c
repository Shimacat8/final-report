#include "save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>     /* _mkdir */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>    /* MoveFileExA；這個檔案不引用 raylib，不會和它衝突 */
#endif

const char *save_path(void)
{
    static char path[1024];
    const char *base = getenv("APPDATA");
    if (!base || !*base) return "save.txt";

    snprintf(path, sizeof path, "%s\\Runner", base);
#ifdef _WIN32
    _mkdir(path);       /* 已經存在也沒關係 */
#endif
    snprintf(path, sizeof path, "%s\\Runner\\save.txt", base);
    return path;
}

void save_fix(Progress *p)
{
    const unsigned all_characters = (1u << CHARACTER_COUNT) - 1u;
    const unsigned all_accessories = (1u << ACCESSORY_COUNT) - 1u;

    if (p->high_score < 0) p->high_score = 0;
    if (p->coins < 0) p->coins = 0;

    p->characters_unlocked &= all_characters;
    p->characters_unlocked |= 1u << CHARACTER_A;
    if ((int)p->character_selected < 0 || (int)p->character_selected >= CHARACTER_COUNT ||
        !(p->characters_unlocked & (1u << p->character_selected)))
        p->character_selected = CHARACTER_A;

    p->accessories_unlocked &= all_accessories;
    if (p->accessory_selected < 0 || p->accessory_selected >= ACCESSORY_COUNT ||
        !(p->accessories_unlocked & (1u << p->accessory_selected)))
        p->accessory_selected = ACCESSORY_NONE;
}

bool save_same(const Progress *a, const Progress *b)
{
    return a->high_score == b->high_score && a->coins == b->coins &&
           a->characters_unlocked == b->characters_unlocked &&
           a->character_selected == b->character_selected &&
           a->accessories_unlocked == b->accessories_unlocked &&
           a->accessory_selected == b->accessory_selected;
}

bool save_load(const char *path, Progress *p)
{
    *p = game_new_progress();

    FILE *f = fopen(path, "r");
    if (!f) return false;

    char line[256];
    int  version = 0;
    if (!fgets(line, sizeof line, f) || sscanf(line, "RUNNER_SAVE %d", &version) != 1 || version < 1) {
        fclose(f);
        return false;       /* 不是存檔，或第一行壞了 */
    }

    while (fgets(line, sizeof line, f)) {
        char name[64];
        long long value;
        if (sscanf(line, "%63s %lld", name, &value) != 2) continue;      /* 讀不懂的行略過 */
        if (value < -1000000000LL || value > 1000000000LL) continue;   /* 太大的數字當成壞掉 */

        int v = (int)value;
        if (strcmp(name, "high_score") == 0)                p->high_score = v;
        else if (strcmp(name, "coins") == 0)                p->coins = v;
        else if (strcmp(name, "characters_unlocked") == 0)  p->characters_unlocked = (unsigned)v;
        else if (strcmp(name, "character_selected") == 0)   p->character_selected = (CharacterId)v;
        else if (strcmp(name, "accessories_unlocked") == 0) p->accessories_unlocked = (unsigned)v;
        else if (strcmp(name, "accessory_selected") == 0)   p->accessory_selected = v;
    }
    fclose(f);

    save_fix(p);
    return true;
}

bool save_store(const char *path, const Progress *p)
{
    char tmp[1100];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);

    FILE *f = fopen(tmp, "w");
    if (!f) return false;
    fprintf(f, "RUNNER_SAVE %d\n", SAVE_VERSION);
    fprintf(f, "high_score %d\n", p->high_score);
    fprintf(f, "coins %d\n", p->coins);
    fprintf(f, "characters_unlocked %u\n", p->characters_unlocked);
    fprintf(f, "character_selected %d\n", (int)p->character_selected);
    fprintf(f, "accessories_unlocked %u\n", p->accessories_unlocked);
    fprintf(f, "accessory_selected %d\n", p->accessory_selected);
    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        remove(tmp);
        return false;
    }

#ifdef _WIN32
    ok = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    ok = rename(tmp, path) == 0;
#endif
    if (!ok) remove(tmp);
    return ok;
}
