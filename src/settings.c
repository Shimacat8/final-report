#include "settings.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define MAX_METERS        100000
#define MIN_SKILL_METERS  50        /* 太短的話技能一結束就又發動 */

static int clamp_int(int v, int lo, int hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void settings_fix(Settings *s)
{
    s->unlock_meters_b = clamp_int(s->unlock_meters_b, 0, MAX_METERS);
    s->unlock_meters_c = clamp_int(s->unlock_meters_c, 0, MAX_METERS);
    s->skill_energy_meters = clamp_int(s->skill_energy_meters, MIN_SKILL_METERS, MAX_METERS);
    s->wall_min_meters = clamp_int(s->wall_min_meters, 0, MAX_METERS);
    if (!(s->wall_chance >= 0.0f)) s->wall_chance = 0.0f;      /* 也擋下 NaN */
    if (s->wall_chance > 1.0f) s->wall_chance = 1.0f;
}

bool settings_load(const char *path, Settings *s)
{
    *s = game_default_settings();

    FILE *f = fopen(path, "r");
    if (!f) return false;

    char line[256];
    while (fgets(line, sizeof line, f)) {
        char   name[64];
        double value;
        if (line[0] == '#' || sscanf(line, "%63s %lf", name, &value) != 2) continue;
        if (!isfinite(value)) continue;
        if (value > 1e9) value = 1e9;       /* 轉成 int 前先限制，避免溢位 */
        if (value < -1e9) value = -1e9;

        int meters = (int)lround(value);
        if (strcmp(name, "unlock_meters_b") == 0)          s->unlock_meters_b = meters;
        else if (strcmp(name, "unlock_meters_c") == 0)     s->unlock_meters_c = meters;
        else if (strcmp(name, "skill_energy_meters") == 0) s->skill_energy_meters = meters;
        else if (strcmp(name, "wall_min_meters") == 0)     s->wall_min_meters = meters;
        else if (strcmp(name, "wall_chance") == 0)         s->wall_chance = (float)value;
    }
    fclose(f);

    settings_fix(s);
    return true;
}

bool settings_store(const char *path, const Settings *s)
{
    FILE *f = fopen(path, "w");
    if (!f) return false;

    fprintf(f, "# Runner settings. Change a number, save this file, then restart the game.\n");
    fprintf(f, "# Delete this file to go back to the default values.\n");
    fprintf(f, "\n");
    fprintf(f, "# Best single-run distance (meters) needed to unlock character B and C.\n");
    fprintf(f, "unlock_meters_b %d\n", s->unlock_meters_b);
    fprintf(f, "unlock_meters_c %d\n", s->unlock_meters_c);
    fprintf(f, "\n");
    fprintf(f, "# Distance (meters) B and C must run to fill the energy bar and fire their skill.\n");
    fprintf(f, "# At least %d.\n", MIN_SKILL_METERS);
    fprintf(f, "skill_energy_meters %d\n", s->skill_energy_meters);
    fprintf(f, "\n");
    fprintf(f, "# Rock walls only appear after this distance (meters).\n");
    fprintf(f, "wall_min_meters %d\n", s->wall_min_meters);
    fprintf(f, "\n");
    fprintf(f, "# How often a rock wall appears, from 0 (never) to 1 (as often as possible).\n");
    fprintf(f, "wall_chance %g\n", (double)s->wall_chance);

    bool ok = !ferror(f);
    if (fclose(f) != 0) ok = false;
    return ok;
}
