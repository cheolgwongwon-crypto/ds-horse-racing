/*
 * tools/preview.c - host-side test + screenshot harness for DERBY DS
 *
 * Builds the exact same game.c / gfx.c that goes into the NDS ROM, drives the
 * game with scripted inputs, dumps 256x384 (top+bottom) PPM screenshots and
 * prints balance / odds calibration statistics.
 *
 *   zig cc -O2 -o preview tools/preview.c source/game.c source/gfx.c
 *   mkdir -p shots; ./preview shots  -> writes shots/NN_name.ppm
 *   ./preview stats [n]        -> Monte Carlo race statistics
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/game.h"

static uint16_t top_fb[SCREEN_W * SCREEN_H];
static uint16_t bot_fb[SCREEN_W * SCREEN_H];

static void save_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H * 2);
    int s, i;
    for (s = 0; s < 2; s++) {
        const uint16_t *fb = s == 0 ? top_fb : bot_fb;
        for (i = 0; i < SCREEN_W * SCREEN_H; i++) {
            uint16_t c = fb[i];
            int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
            if (!(c & 0x8000)) { r = g = b = 0; }
            unsigned char px[3];
            px[0] = (unsigned char)((r * 255) / 31);
            px[1] = (unsigned char)((g * 255) / 31);
            px[2] = (unsigned char)((b * 255) / 31);
            fwrite(px, 1, 3, f);
        }
    }
    fclose(f);
}

static void shot(Game *g, const char *name)
{
    char path[256];
    game_render_top(g, top_fb);
    game_render_bottom(g, bot_fb);
    snprintf(path, sizeof path, "shots/%s.ppm", name);
    save_ppm(path);
}

static void step(Game *g, uint16_t down, uint16_t held, int touch, int tdown, int tx, int ty)
{
    GameInput in;
    in.keys_down = down;
    in.keys_held = held;
    in.touch = touch;
    in.touch_down = tdown;
    in.tx = tx;
    in.ty = ty;
    game_update(g, &in);
}

static void idle(Game *g, int frames)
{
    int i;
    for (i = 0; i < frames; i++) step(g, 0, 0, 0, 0, 0, 0);
}

static void run_shots(void)
{
    Game g;
    game_init(&g);
    g.rng = 0x13572468u;   /* fixed seed for reproducible screenshots */

    idle(&g, 30);
    shot(&g, "01_title");

    /* start */
    step(&g, GK_A, GK_A, 0, 0, 0, 0);
    idle(&g, 10);
    shot(&g, "02_bet");

    /* pick GOLD 420 (row 2) by touch, raise bet to 500 */
    step(&g, 0, 0, 1, 1, 120, 66);
    idle(&g, 20);
    shot(&g, "03_bet_sel");

    /* start race with A */
    step(&g, GK_A, GK_A, 0, 0, 0, 0);
    idle(&g, 65);
    shot(&g, "04_countdown");
    idle(&g, 120);
    idle(&g, 8);
    shot(&g, "05_go");

    /* race: cheer as soon as ready and let it run */
    int f;
    for (f = 0; f < 600; f++) {
        uint16_t kd = 0;
        if (g.cheer_q8 >= 25600) kd = GK_A;
        step(&g, kd, kd, 0, 0, 0, 0);
        if (f == 420) shot(&g, "06_race");
    }
    shot(&g, "07_race_late");

    int guard = 0;
    while (g.state == ST_RACE && guard++ < 4000) {
        uint16_t kd = 0;
        if (g.cheer_q8 >= 25600) kd = GK_A;
        step(&g, kd, kd, 0, 0, 0, 0);
    }
    idle(&g, 20);
    shot(&g, "08_result");

    printf("after race: state=%d bank=%d races=%d wins=%d best=%d winner=%d sel=%d profit=%d\n",
           g.state, g.bank, g.races, g.wins, g.best, g.winner, g.sel, g.last_profit);

    /* next race -> betting again */
    idle(&g, 20);
    step(&g, GK_A, GK_A, 0, 0, 0, 0);
    idle(&g, 5);
    shot(&g, "09_bet_race2");

    /* race 2: tap the favourite row, tap ALL, start and cheer to win */
    {
        int i, best = 0;
        for (i = 1; i < 5; i++) if (g.r[i].odds10 < g.r[best].odds10) best = i;
        step(&g, 0, 0, 1, 1, 120, 18 + best * 24 + 8);
        idle(&g, 3);
        step(&g, 0, 0, 1, 1, 220, 150);          /* ALL bet button */
        idle(&g, 3);
        shot(&g, "09b_bet_fav_all");
        step(&g, 0, 0, 1, 1, 128, 176);          /* tap START RACE */
        idle(&g, 5);
        guard = 0;
        while (g.state == ST_RACE && guard++ < 5000) {
            uint16_t kd = (g.cheer_q8 >= 25600 && g.countdown_t == 0) ? GK_A : 0;
            step(&g, kd, kd, 0, 0, 0, 0);
        }
        idle(&g, 30);
        shot(&g, "10_result_race2");
        printf("race2: winner=%d sel=%d won=%d bank=%d profit=%d\n", g.winner, g.sel, g.winner == g.sel, g.bank, g.last_profit);
    }
}

/* ---------------- Monte Carlo statistics ---------------- */
static void run_stats(int n)
{
    Game g;
    int i;
    long total_frames = 0;
    int hw[5][2];
    int odds_bucket_n[5] = {0}, odds_bucket_w[5] = {0};
    int bank_after = 0;
    double sum_profit = 0;

    /* bucket by odds: <2.0, 2.0-2.9, 3.0-3.9, 4.0-4.9, >=5.0 */
    game_init(&g);
    g.rng = 0xC0FFEE11u;
    for (i = 0; i < 5; i++) { hw[i][0] = hw[i][1] = 0; }

    int races = 0;
    while (races < n) {
        /* we are in ST_BET after game_init/setup */
        int odds10[5];
        for (i = 0; i < 5; i++) odds10[i] = g.r[i].odds10;
        /* no player boost: pick a horse but never cheer -> pure baseline */
        g.bet = 0;   /* free bet so bankroll is meaningless here */
        g.sel = 0;
        for (i = 0; i < 5; i++) { int tmp = g.r[i].odds10; (void)tmp; }
        /* start race without touching bankroll */
        g.bank = 1000000;
        g.bet = 100;
        g.state = ST_BET;
        g.hold_key = 0;
        /* bypass: call game_start_race directly */
        game_start_race(&g);
        int guard = 0;
        while (g.state == ST_RACE && guard++ < 6000) {
            step(&g, 0, 0, 0, 0, 0, 0);
        }
        total_frames += guard;
        int w = g.winner;
        hw[w][0]++;
        hw[w][1]++;
        int b;
        for (b = 0; b < 5; b++) if (w == b) break;
        for (i = 0; i < 5; i++) {
            int ob;
            if (odds10[i] < 20) ob = 0;
            else if (odds10[i] < 30) ob = 1;
            else if (odds10[i] < 40) ob = 2;
            else if (odds10[i] < 50) ob = 3;
            else ob = 4;
            odds_bucket_n[ob]++;
            if (i == w) odds_bucket_w[ob]++;
        }
        races++;
        /* next race */
        g.race_no++;
        game_setup_race(&g);
    }

    printf("=== baseline (no cheer) %d races ===\n", n);
    printf("avg race frames: %.1f  (%.2f s including countdown)\n", (double)total_frames / n, (double)total_frames / n / 60.0);
    const char *names[5] = { "MINT COMET", "RED THUNDER", "GOLD 420", "SHADOW BYTE", "LUCKY STAR" };
    for (i = 0; i < 5; i++)
        printf("  %-12s wins %5d (%.1f%%)\n", names[i], hw[i][0], 100.0 * hw[i][0] / n);
    const char *bl[5] = { "x1.6-1.9", "x2.0-2.9", "x3.0-3.9", "x4.0-4.9", "x5.0-6.5" };
    printf("odds calibration (actual win rate of horses in each odds band):\n");
    for (i = 0; i < 5; i++) {
        if (odds_bucket_n[i])
            printf("  %s : n=%6d  win=%5.1f%%\n", bl[i], odds_bucket_n[i], 100.0 * odds_bucket_w[i] / odds_bucket_n[i]);
    }
    (void)bank_after; (void)sum_profit; (void)i;
}

/* ---------------- full-game loop simulation with an auto player ---------------- */
static void run_sim(int n, int smart)
{
    Game g;
    game_init(&g);
    g.rng = 0x5EED1234u;
    int r;
    int wins = 0, losses = 0, refills = 0;
    long frames = 0;
    for (r = 0; r < n; r++) {
        /* betting: pick favourite (lowest odds) if smart else horse 0 */
        int pick = 0;
        if (smart) {
            int i;
            for (i = 1; i < 5; i++) if (g.r[i].odds10 < g.r[pick].odds10) pick = i;
        } else {
            pick = (int)(g.rng % 5);
        }
        g.sel = pick;
        g.bet = (g.bank >= 100) ? 100 : g.bank;
        if (g.bet <= 0) { refills++; g.bank += 500; g.bet = 100; }
        game_start_race(&g);
        int guard = 0;
        while (g.state == ST_RACE && guard++ < 6000) {
            uint16_t kd = 0;
            if (smart && g.cheer_q8 >= 25600 && g.countdown_t == 0) kd = GK_A;
            step(&g, kd, kd, 0, 0, 0, 0);
        }
        frames += guard;
        if (g.winner == pick) wins++; else losses++;
        if (g.bank <= 0) { refills++; g.bank += 500; }
        g.race_no++;
        game_setup_race(&g);
    }
    printf("=== full game sim, %d races, %s player ===\n", n, smart ? "smart(cheer+favourite)" : "random");
    printf("wins %d (%.1f%%)  losses %d  refills %d  final bank %d  avg frames %.1f\n",
           wins, 100.0 * wins / n, losses, refills, g.bank, (double)frames / n);
}

/* dump per-race rows for offline odds fitting: spd,sta,lck,odds10,won,race */
static void run_dump(int n)
{
    Game g;
    int r, i;
    game_init(&g);
    g.rng = 0xABCD1234u;
    printf("race,idx,spd,sta,lck,odds10,won\n");
    for (r = 0; r < n; r++) {
        g.bank = 1000000; g.bet = 100; g.sel = 0; g.state = ST_BET; g.hold_key = 0;
        game_start_race(&g);
        int guard = 0;
        while (g.state == ST_RACE && guard++ < 6000) step(&g, 0, 0, 0, 0, 0, 0);
        for (i = 0; i < 5; i++)
            printf("%d,%d,%d,%d,%d,%d,%d\n", r, i, g.r[i].spd, g.r[i].sta, g.r[i].lck, g.r[i].odds10, g.winner == i);
        g.race_no++;
        game_setup_race(&g);
    }
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "dump") == 0) {
        run_dump(argc >= 3 ? atoi(argv[2]) : 1000);
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "stats") == 0) {
        run_stats(argc >= 3 ? atoi(argv[2]) : 2000);
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "sim") == 0) {
        run_sim(argc >= 3 ? atoi(argv[2]) : 500, 1);
        run_sim(argc >= 3 ? atoi(argv[2]) : 500, 0);
        return 0;
    }
    run_shots();
    return 0;
}
