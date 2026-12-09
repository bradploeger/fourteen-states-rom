/*
 * Fourteen States for the Super NES.
 * An Appalachian Trail thru-hike in the spirit of The Oregon Trail.
 * Port of the web game at bradploeger.com. One sitting, no saves.
 */
#include <snes.h>
#include <string.h>
#include "pal.h"
#include "assets.h"
#include "game.h"

/* ---------- video memory (word addresses) ---------- */
#define NEAR_T 0x0000
#define FAR_T 0x2000
#define NEAR_M 0x3800
#define FAR_M 0x4000
#define FONT_T 0x5000
#define TXT_M 0x5400
#define OBJ_T 0x6000

#define P_TEXT 0
#define P_HI 1
#define P_DIM 2
#define P_GOOD 3
#define P_BAD 4

#define LEN 21979
#define LASTDAY 364

/* ---------- state ---------- */
u16 tbuf[448];
u8 tdirty, showstat;
s16 nscroll;
u16 fscroll;
u8 walking, anim, look, npc, hiker_on, stillon, sceneset, farset, crewshown;
u8 sprflip;

u8 age, dir, gear, pace, ration, sleep, tag, friends, crew, left, met, vow, crumb, vet, over, mid, warnq, warnk;
s16 hp, en, mo, body, legs;
s16 money;
u16 spent;
u16 pos, target, daystart, ml, walked, best, lastmi;
u16 day, start, kopen, kclose, driftto;
u8 food, fuel, hikedays, zeros, magic, ribs, ills, nshel, ntent, ntown;
u16 shoe;
u8 cid[3], cday[3], ncond;
u8 wk, snow;
s8 hi, lo, drift;
u8 tseen[8], lseen[3], pseen[2];
u8 lastev, lastsleep, sickn;
u8 chain, waitf, woodsdone;

char dyn[200];
char line[34];
char ttl[34];
u16 optsi[9];
const char *optp[9];
u8 msel;
u8 autoplay, ahint;

const u8 MLEN[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
const char *const MON[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
const char *const WXN[] = {"Clear", "Cloudy", "Rain", "Thunderstorms", "Snow", "Hot"};
const char *const PACEN[] = {"Easy", "Steady", "Hard"};
const char *const FOODN[] = {"Hearty", "Normal", "Meager"};
const u8 PACEM[] = {76, 100, 124};
const u16 PACEE[] = {185, 285, 400};
const u8 PACEI[] = {50, 100, 210};

/* ---------- small helpers ---------- */
const char *pk(u8 c, const char *a, const char *b)
{
    if (c)
        return a;
    return b;
}

u8 pre(const char *a, const char *b)
{
    while (*b)
    {
        if (*a != *b)
            return 0;
        a++;
        b++;
    }
    return 1;
}

u16 rs, ticks;
u16 xr(void)
{
    rs ^= rs << 7;
    rs ^= rs >> 9;
    rs ^= rs << 8;
    return rs;
}

u16 rnd(u16 n)
{
    return xr() % n;
}

s16 clampv(s16 v, s16 a, s16 b)
{
    if (v < a)
        return a;
    if (v > b)
        return b;
    return v;
}

u16 doy(u8 m, u8 d)
{
    u16 n;
    u8 i;
    n = 0;
    for (i = 0; i < m - 1; i++)
        n += MLEN[i];
    return n + d - 1;
}

void datestr(char *o, u16 n)
{
    u8 m;
    m = 0;
    while (m < 11 && n >= MLEN[m])
    {
        n -= MLEN[m];
        m++;
    }
    sprintf(o, "%s %d", MON[m], n + 1);
}

void moneystr(char *o, s16 v)
{
    if (v < 0)
        v = 0;
    if (v >= 1000)
        sprintf(o, "$%d,%d%d%d", v / 1000, (v / 100) % 10, (v / 10) % 10, v % 10);
    else
        sprintf(o, "$%d", v);
}

u8 bit(u8 *a, u8 i)
{
    return (a[i >> 3] >> (i & 7)) & 1;
}

void setbit(u8 *a, u8 i)
{
    a[i >> 3] |= 1 << (i & 7);
}

void clrbit(u8 *a, u8 i)
{
    a[i >> 3] &= ~(1 << (i & 7));
}

u16 left10(void)
{
    return pos > target ? pos - target : target - pos;
}

u8 bucket(void)
{
    return (pos / 100) > 219 ? 219 : pos / 100;
}

/* ---------- text panel ---------- */
void tclear(void)
{
    u16 i;
    for (i = 0; i < 448; i++)
        tbuf[i] = 0;
    for (i = 0; i < 32; i++)
    {
        tbuf[i] = 97;
        tbuf[13 * 32 + i] = 98;
    }
    for (i = 1; i < 13; i++)
    {
        tbuf[i * 32] = 99;
        tbuf[i * 32 + 31] = 100;
    }
    tdirty = 1;
}

void tput(u8 x, u8 y, const char *s, u8 pal)
{
    u16 *p;
    u16 a;
    p = tbuf + (y - 14) * 32 + x;
    a = (pal << 10) | 0x2000;
    while (*s && x < 31)
    {
        *p = ((u16)(*s) - 32) | a;
        p++;
        s++;
        x++;
    }
    tdirty = 1;
}

void tblank(u8 y)
{
    u16 *p;
    u8 i;
    p = tbuf + (y - 14) * 32 + 1;
    for (i = 1; i < 31; i++)
    {
        *p = 0;
        p++;
    }
    tdirty = 1;
}

void status(void)
{
    char m[12];
    tblank(15);
    tblank(16);
    tblank(17);
    if (!showstat)
        return;
    datestr(m, day);
    sprintf(line, "%s, day %d", m, day - start + 1);
    tput(2, 15, line, P_DIM);
    sprintf(line, "Mile %d.%d", pos / 10, pos % 10);
    tput(30 - strlen(line), 15, line, P_TEXT);
    sprintf(line, "Health %d", hp / 10);
    tput(2, 16, line, hp < 350 ? P_BAD : P_TEXT);
    sprintf(line, "Energy %d", en / 10);
    tput(13, 16, line, en < 300 ? P_BAD : P_TEXT);
    sprintf(line, "Mood %d", mo / 10);
    tput(31 - strlen(line), 16, line, mo < 300 ? P_BAD : P_TEXT);
    sprintf(line, "Food %d.%d", food / 10, food % 10);
    tput(2, 17, line, food < 20 ? P_BAD : P_TEXT);
    moneystr(m, money);
    tput(12, 17, m, money < 300 ? P_BAD : P_TEXT);
    if (tag)
        tput(22, 17, "Hang tag", P_GOOD);
    else
        tput(24, 17, "No tag", P_DIM);
}

/* ---------- sprites ---------- */
#define CREWX 27
void drawsprites(void)
{
    u16 g;
    u8 f, i, n;
    s16 x;
    f = walking ? (anim >> 3) & 3 : 0;
    if (hiker_on)
    {
        g = (tag ? 64 : 0) + f * 4;
        if (stillon)
            oamSet(0, STPOS[stillon * 3 - 3], STPOS[stillon * 3 - 2], 3, STPOS[stillon * 3 - 1], 0, g, 0);
        else
            oamSet(0, 105, 74, 3, sprflip, 0, g, 0);
        oamSetEx(0, OBJ_LARGE, OBJ_SHOW);
    }
    else
        oamSetVisible(0, OBJ_HIDE);
    n = (hiker_on && !stillon) ? crewshown : 0;
    for (i = 0; i < 3; i++)
    {
        if (i < n)
        {
            x = sprflip ? 105 + CREWX * (i + 1) : 105 - CREWX * (i + 1);
            oamSet(4 + i * 4, x, 74, 3, sprflip, 0, 128 + i * 64 + (walking ? ((anim >> 3) + i + 1) & 3 : 0) * 4, 1 + i);
            oamSetEx(4 + i * 4, OBJ_LARGE, OBJ_SHOW);
        }
        else
            oamSetVisible(4 + i * 4, OBJ_HIDE);
    }
    if (npc && !stillon)
    {
        oamSet(16, sprflip ? 71 : 139, 74, 3, sprflip ? 0 : 1, 0, 320, 4);
        oamSetEx(16, OBJ_LARGE, OBJ_SHOW);
    }
    else
        oamSetVisible(16, OBJ_HIDE);
}

void frame(void)
{
    ticks++;
    if (walking)
    {
        anim++;
        if (sprflip)
        {
            nscroll--;
            fscroll--;
        }
        else
        {
            nscroll++;
            fscroll++;
        }
    }
    drawsprites();
    WaitForVBlank();
    if (tdirty)
    {
        dmaCopyVram((u8 *)tbuf, TXT_M + 14 * 32, 896);
        tdirty = 0;
    }
    bgSetScroll(0, nscroll, 0xFFFF);
    bgSetScroll(1, stillon ? 0 : (fscroll >> 2), 0xFFFF);
}

u16 waitkey(u16 mask)
{
    u16 k;
    for (;;)
    {
        frame();
        k = padsDown(0) & mask;
        if (k)
            return k;
    }
}

/* ---------- screens ---------- */
const char *page(const char *p, u8 *row)
{
    u8 n, sp;
    while (*p && *p != 12 && *row < 27)
    {
        n = 0;
        sp = 255;
        while (*p && *p != 10 && *p != 12 && n < 28)
        {
            if (*p == 32)
                sp = n;
            line[n++] = *p++;
        }
        if (n == 28 && *p && *p != 10 && *p != 12 && *p != 32 && sp != 255)
        {
            p -= n - sp - 1;
            n = sp;
        }
        line[n] = 0;
        tput(2, *row, line, P_TEXT);
        (*row)++;
        while (*p == 32)
            p++;
        if (*p == 10)
            p++;
    }
    return p;
}

/* Shows a title, a body in pages, and up to 9 options. Returns the choice. */
u8 showx(const char *title, u8 tpal, const char *body, u8 n)
{
    const char *p;
    u8 row, sel, i, top, vis;
    u16 k;
    p = body;
    sel = msel;
    msel = 0;
#ifdef AUTO
    if (autoplay)
    {
        u8 j, h;
        h = ahint;
        ahint = 255;
        tclear();
        status();
        tput(2, 18, title, tpal);
        row = 19;
        page(p, &row);
        for (j = 0; j < 4; j++)
            frame();
        if (n == 0)
            return 0;
        if (h != 255 && h < n)
            return h;
        return rnd(n);
    }
#endif
    for (;;)
    {
        tclear();
        status();
        tput(2, 18, title, tpal);
        row = 19;
        p = page(p, &row);
        if (*p == 12)
        {
            p++;
            tput(30, 26, ">", P_HI);
            waitkey(KEY_A | KEY_START | KEY_B);
            continue;
        }
        if (n == 0)
        {
            waitkey(KEY_A | KEY_START);
            return 0;
        }
        if (*p)
        {
            tput(30, 26, ">", P_HI);
            waitkey(KEY_A | KEY_START | KEY_B);
            continue;
        }
        if (27 - row < (n < 3 ? n : 3))
        {
            tput(30, 26, ">", P_HI);
            waitkey(KEY_A | KEY_START | KEY_B);
            tclear();
            status();
            tput(2, 18, title, tpal);
            row = 19;
        }
        vis = 27 - row;
        top = 0;
        for (;;)
        {
            if (sel < top)
                top = sel;
            if (sel >= top + vis)
                top = sel - vis + 1;
            for (i = 0; i < vis; i++)
            {
                tblank(row + i);
                if (top + i < n)
                {
                    tput(2, row + i, pk(top + i == sel, ">", " "), P_HI);
                    tput(4, row + i, optp[top + i], top + i == sel ? P_HI : P_TEXT);
                }
            }
            if (top > 0)
                tput(30, row, "^", P_DIM);
            if (top + vis < n)
                tput(30, row + vis - 1, "v", P_DIM);
            k = waitkey(KEY_A | KEY_START | KEY_UP | KEY_DOWN);
            if (k & (KEY_A | KEY_START))
                return sel;
            if ((k & KEY_UP) && sel > 0)
                sel--;
            if ((k & KEY_DOWN) && sel + 1 < n)
                sel++;
        }
    }
}

void opt(u8 i, const char *s)
{
    optp[i] = s;
}

u8 say(const char *title, u8 tpal, const char *body)
{
    optp[0] = "Continue";
    return showx(title, tpal, body, 1);
}

/* ---------- scenery ---------- */
void fadeout(void)
{
    s8 b;
    for (b = 14; b >= 0; b--)
    {
        setBrightness(b);
        WaitForVBlank();
    }
    setScreenOff();
}

void fadein(void)
{
    u8 b;
    dmaCopyVram((u8 *)tbuf, TXT_M + 14 * 32, 896);
    tdirty = 0;
    for (b = 1; b <= 15; b++)
    {
        drawsprites();
        WaitForVBlank();
        bgSetScroll(0, nscroll, 0xFFFF);
        bgSetScroll(1, stillon ? 0 : (fscroll >> 2), 0xFFFF);
        setBrightness(b);
    }
}

u8 variant(void)
{
    s16 t;
    u16 m;
    u8 fall;
    m = pos / 10;
    t = TEMP[(m / 50 > 44 ? 44 : m / 50) * 53 + (day / 7 > 52 ? 52 : day / 7)];
    if (snow > 2)
        return V_SNOW;
    if ((m > 248 && m < 257) || (m > 381 && m < 389) || (m > 496 && m < 506))
        return V_BALD;
    if (m > 1780 || ELEV[bucket()] > 5000)
        return V_CON;
    fall = day > 240;
    t += 3;
    if (t > 57 || (t > 51 && !fall))
        return V_GREEN;
    if (t > 35 && fall && day < 318)
        return V_FALL;
    if (!fall && t > 46)
        return V_SPRING;
    return V_BARE;
}

void loadwalk(u8 v)
{
    u8 fs;
    fs = v == V_SNOW;
    if (fs)
    {
        dmaCopyVram(&fars_pic, FAR_T, 263 * 32);
        dmaCopyVram(&fars_map, FAR_M, 4096);
        dmaCopyCGram(&fars_pal, 32, 64);
    }
    else
    {
        dmaCopyVram(&far_pic, FAR_T, 246 * 32);
        dmaCopyVram(&far_map, FAR_M, 4096);
        dmaCopyCGram(&far_pal, 32, 64);
    }
    dmaCopyVram(NEARP[v * 3], NEAR_T, NEARL[v]);
    dmaCopyVram(NEARP[v * 3 + 1], NEAR_M, 4096);
    dmaCopyCGram(NEARP[v * 3 + 2], 64, 96);
    bgSetMapPtr(1, FAR_M, SC_64x32);
    bgSetEnable(0);
    sceneset = v;
    stillon = 0;
    hiker_on = 1;
}

/* Back to the walking scene, with a fade if anything has to change. */
void walkscene(void)
{
    u8 v;
    v = variant();
    if (!stillon && v == sceneset)
        return;
    fadeout();
    loadwalk(v);
    fadein();
}

void still(u8 s)
{
    if (stillon == s + 1)
        return;
    fadeout();
    dmaCopyVram(STP[s * 3], FAR_T, STL[s]);
    dmaCopyVram(STP[s * 3 + 1], FAR_M, 2048);
    dmaCopyCGram(STP[s * 3 + 2], 32, 192);
    bgSetMapPtr(1, FAR_M, SC_32x32);
    bgSetDisable(0);
    stillon = s + 1;
    hiker_on = STPOS[s * 3] != 255;
    walking = 0;
    fadein();
    sceneset = 255;
}

void loadlook(void)
{
    dmaCopyVram(LOOKP[look * 2], OBJ_T, 4096);
    dmaCopyCGram(LOOKP[look * 2 + 1], 128, 32);
}

void loadnpc(u8 i)
{
    setScreenOff();
    dmaCopyVram(NPCP[i * 2], OBJ_T + 320 * 16, 2048);
    dmaCopyCGram(NPCP[i * 2 + 1], 128 + 64, 32);
    setBrightness(15);
}

void loadcrew(void)
{
    u8 i;
    setScreenOff();
    for (i = 0; i < 3; i++)
    {
        dmaCopyVram(NPCP[(3 + crew * 3 + i) * 2], OBJ_T + (128 + i * 64) * 16, 2048);
        dmaCopyCGram(NPCP[(3 + crew * 3 + i) * 2 + 1], 128 + 16 + i * 16, 32);
    }
    setBrightness(15);
}

void setcrew(void)
{
    crewshown = friends ? 3 : (day < driftto ? 2 : 0);
}

/* ---------- rules ---------- */
void addmo(s16 v)
{
    s16 f;
    if (v < 0)
        v = v * 100 / AGEGRIT[age - 18];
    else
    {
        f = 135 - mo * 10 / 95;
        f = clampv(f, 25, 100);
        v = v * f / 100;
    }
    mo = clampv(mo + v, 0, 1000);
}

void adden(s16 v)
{
    en = clampv(en + v, 0, 1000);
}

void addhp(s16 v)
{
    hp = clampv(hp + v, 0, 1000);
}

void addbody(s16 v)
{
    body = clampv(body + v, 0, 1000);
}

void addfood(s16 v)
{
    food = clampv((s16)food + v, 0, 140);
}

void pay(s16 v)
{
    if (v > money)
        v = money;
    money -= v;
    spent += v;
}

u8 hascond(u8 id)
{
    u8 i;
    for (i = 0; i < ncond; i++)
        if (cid[i] == id)
            return 1;
    return 0;
}

void afflict(u8 id)
{
    u16 d;
    if (hascond(id) || ncond >= 3)
        return;
    d = CDAYS[id] * 10;
    if (!CSICK[id] && GX_AID[gear])
        d = d * 65 / 100;
    d = d * 100 / AGEREC[age - 18];
    if (d < 20)
        d = 20;
    cid[ncond] = id;
    cday[ncond] = d > 250 ? 250 : d;
    ncond++;
    ills++;
    addmo(CSICK[id] ? -90 : -60);
    if (CSICK[id])
        still(ST_CAMP_TENT);
    say(STR(CNAME[id]), P_BAD, STR(CTEXT[id]));
}

void heal(u8 rest)
{
    u8 i, j;
    for (i = 0; i < ncond; i++)
    {
        addhp(rest ? CHP[cid[i]] * 45 / 100 : CHP[cid[i]]);
        j = rest ? 26 : (pace == 2 && !CSICK[cid[i]] ? 2 : pace == 0 ? 13 : 10);
        cday[i] = cday[i] > j ? cday[i] - j : 0;
    }
    j = 0;
    for (i = 0; i < ncond; i++)
        if (cday[i] > 0)
        {
            cid[j] = cid[i];
            cday[j] = cday[i];
            j++;
        }
    ncond = j;
}

u8 wetnow(void)
{
    return wk == 2 || wk == 3 || wk == 4;
}

void weather(void)
{
    s16 t, r, bed;
    u8 wet;
    t = TEMP[((pos / 10) / 50 > 44 ? 44 : (pos / 10) / 50) * 53 + (day / 7 > 52 ? 52 : day / 7)];
    wet = wetnow();
    drift = (s8)(drift * 6 / 10 + (s16)rnd(15) - 7);
    t += drift;
    r = rnd(100);
    wk = 0;
    if (r < (wet ? 46 : 24))
        wk = 2;
    else if (r < (wet ? 60 : 45))
        wk = 1;
    if (wk == 2 && t < 34)
        wk = 4;
    else if (wk == 2 && t > 60 && rnd(100) < 35)
        wk = 3;
    if (wk == 0 && t + 9 > 88)
        wk = 5;
    hi = (s8)(t + (wk == 0 || wk == 5 ? 11 : 6));
    lo = (s8)(t - (wk == 0 ? 12 : 7));
    bed = clampv((27 - t) * 11 / 10, 0, 26);
    if (t > 38)
        snow = snow * 6 / 10;
    else
        snow = snow * 93 / 100;
    if (wk == 4)
        snow += 2 + rnd(6);
    if (snow > 40)
        snow = 40;
    if (snow < bed * 7 / 10)
        snow = bed * 7 / 10;
}

u16 packw(void)
{
    return GBASE[gear] + food * 18 / 10 + 22;
}

u8 wtf(void)
{
    s16 w, f;
    w = packw();
    f = 100 - clampv((w - 180) * 95 / 1000, 0, 35) - clampv((w - GCAP[gear] * 10) * 15 / 100, 0, 25);
    return f;
}

u16 estmiles(void)
{
    u16 m;
    u8 i;
    m = 102 + legs * 12 / 100;
    m = m * PACEM[pace] / 100;
    m = m * AGESPD[age - 18] / 100;
    m = m * TERRM[bucket()] / 100;
    m = m * wtf() / 100;
    m = m * (62 + 42 * clampv(en, 0, 700) / 700) / 100;
    m = m * (55 + 45 * clampv(hp, 0, 550) / 550) / 100;
    m = m * (85 + 15 * clampv(mo, 0, 400) / 400) / 100;
    if (snow > 2)
        m = m * (100 - clampv(snow * 24 / 10, 0, 50) * (GX_SPIKES[gear] ? 60 : 100) / 100) / 100;
    if (wk == 2)
        m = m * 93 / 100;
    if (wk == 3)
        m = m * 85 / 100;
    if (wk == 4)
        m = m * 88 / 100;
    if (wk == 5)
        m = m * 92 / 100;
    if (GBOOT[gear])
        m = m * 97 / 100;
    for (i = 0; i < ncond; i++)
        m = m * CMUL[cid[i]] / 100;
    if (m < 8)
        m = 8;
    return m;
}

u8 crowd(void)
{
    if (dir == 0 && day > doy(2, 20) && day < doy(5, 20) && pos < 7000)
        return 18;
    if (day > doy(5, 25) && day < doy(9, 10))
        return 9;
    return 5;
}

u16 nororisk(u8 where)
{
    /* chance per 10000 */
    u16 b;
    b = where == 0 ? 110 : where == 1 ? 15 : where == 2 ? 40 : 8;
    b = b * crowd() / 10;
    if (GX_SOAP[gear])
        b /= 2;
    return b;
}

/* Returns 1 if something happened that ended the hike. */
u8 rollharm(void)
{
    u16 p;
    p = 130;
    p = p * AGEHURT[age - 18] / 100;
    p = p * TERRR[bucket()] / 10;
    p = p * PACEI[pace] / 100;
    if (GX_POLES[gear])
        p = p * 75 / 100;
    p = p * (220 - 140 * clampv(en, 0, 700) / 700) / 100;
    if (snow > 4 && !GX_SPIKES[gear])
        p = p * 15 / 10;
    if (shoe == 0)
        p = p * 16 / 10;
    if (wk == 2)
        p = p * 125 / 100;
    if (legs < 300 && pace == 2 && rnd(1000) < 70 * AGEHURT[age - 18] / 100)
    {
        afflict(1);
        return 0;
    }
    if (legs < 350 && rnd(1000) < (GBOOT[gear] ? 55 : 22) * (lastmi > 100 ? 13 : 8) / 10)
    {
        afflict(0);
        return 0;
    }
    if (rnd(10000) < p)
    {
        if (rnd(1000) < 35 * AGEHURT[age - 18] / 100)
        {
            if (rnd(10) < 6)
            {
                addhp(-450);
                pay(650);
                day += 9;
                en = 900;
                addmo(-140);
                ills++;
                still(ST_TOWN);
                say("A bad fall", P_BAD, "You slip on wet rock and crack your wrist. A rescue crew walks you to the road. The clinic, the splint and nine days on a motel bed cost\nyou $650.");
                return 0;
            }
            over = 5;
            return 1;
        }
        afflict(GBOOT[gear] ? (rnd(3) ? 3 : 2) : (rnd(3) ? 2 : 3));
        return 0;
    }
    if (pos > 7000 && pos < 17800 && day > doy(4, 25) && day < doy(11, 1) && rnd(10000) < (GX_PERM[gear] ? 10 : 42))
    {
        afflict(6);
        return 0;
    }
    if (rnd(1000) < 20 * GWATER[gear] / 100)
    {
        afflict(5);
        return 0;
    }
    if (hi >= 93 && pace != 0 && rnd(100) < (pace == 2 ? 12 : 4))
    {
        afflict(8);
        return 0;
    }
    if (rnd(10000) < 35)
        afflict(9);
    return 0;
}

void eat(void)
{
    u8 need;
    need = ration == 0 ? 14 : ration == 1 ? 10 : 6;
    if (legs > 600)
        need++;
    if (food >= need)
    {
        food -= need;
        addbody(ration == 0 ? 2 : ration == 1 ? -3 : -12);
        if (ration == 2)
            addmo(-10);
        if (ration == 0)
            addmo(6);
    }
    else
    {
        food = 0;
        addbody(-40);
        addhp(-35);
        adden(-90);
        addmo(-50);
    }
}

void checkend(void)
{
    if (over != 255)
        return;
    if (hp <= 0)
    {
        over = 3;
        return;
    }
    if (mo <= 0)
    {
        if (!warnq)
        {
            warnq = 1;
            mo = 220;
            say(STR(FT_NEVERQUIT), P_HI, STR(FB_NEVERQUIT));
        }
        else
        {
            over = 4;
            return;
        }
    }
    if (day > LASTDAY)
    {
        over = 2;
        return;
    }
    if (dir == 0 && day >= kclose)
        over = 1;
}

void newday(void)
{
    day++;
    weather();
    setcrew();
    checkend();
}

/* kind: 0 shelter, 1 tent, 2 rest day in camp */
void night(u8 rest)
{
    s16 rec, warm, gap;
    u8 w, wet;
    w = sleep;
    wet = wetnow();
    if (w == 0 && rnd(100) < clampv((crowd() - 8) * 35 / 10 + (wet ? 12 : 0), 2, 50))
        w = 1;
    lastsleep = w;
    rec = 260 * AGEREC[age - 18] / 100;
    if (w == 0)
    {
        rec += wet ? 20 : -10;
        addmo(7);
    }
    else
        rec += (GCOZY[gear] ? 30 : 10) - (wet ? (100 - GWET[gear]) * 18 / 10 : 0);
    rec += GPADC[gear] * 20;
    if (GSTOVE[gear])
    {
        if (fuel >= 1)
            fuel--;
        else
        {
            addmo(-9);
            rec -= 10;
        }
    }
    else
        addmo(-2);
    eat();
    if (body < 550)
        rec = rec * (50 + body * 50 / 550) / 100;
    warm = GBAG[gear] - GCLOTH[gear] - GPAD[gear] + (w == 0 ? 3 : 0) + (w == 1 ? GCOLD[gear] : 0) - 4;
    gap = warm - lo;
    if (gap > 0)
    {
        rec -= clampv(gap * 85 / 10, 0, 170);
        addmo(-clampv(gap * 32 / 10, 0, 60));
        addhp(-clampv(gap * 3, 0, 80));
        if (gap > 7 && rnd(100) < clampv(gap * 16 / 10 * (wet ? 18 : 10) / 10, 0, 50))
            afflict(7);
    }
    adden(rec < 30 ? 30 : rec);
    heal(rest);
    if (body > 250 && food > 0 && !(ncond && CSICK[cid[0]]))
        addhp(13 * AGEREC[age - 18] / 100);
    if (body < 250)
        addhp(-12);
    addmo(-((hikedays > 25 && hikedays < 110) ? 23 : 18) + (friends ? 4 : 0) + (vow ? 3 : 0) - (en < 250 ? 12 : 0));
    if (w == 0)
        nshel++;
    else
        ntent++;
    if (rnd(10000) < nororisk(w))
        afflict(4);
    newday();
}

/* ---------- events ---------- */
const u8 *evp;
u8 rd8(void)
{
    return *evp++;
}
s16 rd16(void)
{
    s16 v;
    v = evp[0] | (evp[1] << 8);
    evp += 2;
    return v;
}

u8 condok(u8 op, s16 a, s16 b)
{
    switch (op)
    {
    case 1:
        return day >= a && day <= b;
    case 2:
        return pos >= a * 10 && pos <= b * 10;
    case 3:
        return hikedays >= a;
    case 6:
        return sleep == a;
    case 7:
        return wk == a || (b && wk == b);
    case 8:
        return money < a;
    case 9:
        return mo < a * 10;
    case 10:
        return friends == a;
    case 11:
        return !tag;
    case 12:
        return left < a && left >= b;
    case 13:
        return day >= driftto;
    case 14:
        return GWATER[gear] == 4 && lo < 24;
    case 15:
        return 1;
    case 16:
        return day > 80;
    case 17:
        return snow > a;
    }
    return 1;
}

u16 evweight(u8 id)
{
    u8 w, n, i, op;
    s16 a, b;
    u16 wt;
    evp = EVB + EVOFF[id];
    w = rd8();
    rd8();
    rd8();
    n = rd8();
    if (!w)
        return 0;
    wt = w;
    for (i = 0; i < n; i++)
    {
        op = rd8();
        a = rd16();
        b = rd16();
        if (!condok(op, a, b))
            return 0;
        if (op == 15)
            wt = wt * crowd() / 10 + 3;
    }
    return wt;
}

void effects(u8 n)
{
    u8 i, op;
    s16 v;
    for (i = 0; i < n; i++)
    {
        op = rd8();
        v = rd16();
        switch (op)
        {
        case 1:
            addmo(v * 10);
            break;
        case 2:
            adden(v * 10);
            break;
        case 3:
            addhp(v * 10);
            break;
        case 4:
            addbody(v * 10);
            break;
        case 5:
            addfood(v);
            break;
        case 6:
            pay(v);
            break;
        case 7:
            money += v;
            break;
        case 8:
            ml = ml * v / 100;
            break;
        case 9:
            day += v;
            break;
        case 10:
            chain = 200 + v;
            break;
        case 13:
            over = v;
            break;
        case 14:
            zeros += v;
            break;
        case 15:
            friends = 1;
            crew = v;
            loadcrew();
            setcrew();
            break;
        case 16:
            friends = 0;
            left++;
            driftto = day + 7;
            setcrew();
            break;
        case 17:
            met = 1;
            break;
        case 18:
            vow = 1;
            break;
        case 19:
            crumb = 1;
            break;
        case 20:
            vet = 1;
            break;
        case 21:
            food = food - (food * v + 99) / 100;
            break;
        case 22:
            chain = v + 1;
            break;
        case 24:
            if (ml < v)
                ml = v;
            break;
        case 26:
            fuel = clampv((s16)fuel + v, 0, 48);
            break;
        case 28:
            ribs++;
            break;
        case 29:
            ml = 0;
            waitf = 1;
            break;
        case 30:
            for (op = 0; op < ncond; op++)
                if (!CDOC[cid[op]] && cday[op] > v)
                    cday[op] -= v;
            break;
        }
    }
}

void runevent(u8 id)
{
    u8 w, n, i, st, nch, pick, pct, ne;
    u16 title, text, res;
    const u8 *ch;
    evp = EVB + EVOFF[id];
    w = rd8();
    rd8();
    st = rd8();
    n = rd8();
    evp += n * 5;
    title = rd16();
    text = rd16();
    nch = rd8();
    ch = evp;
    for (i = 0; i < nch; i++)
    {
        optp[i] = STR(rd16());
        rd8();
        n = rd8();
        evp += n * 3 + 2;
        n = rd8();
        evp += n * 3 + 2;
    }
    if (st != 255)
        still(st);
    if (id >= EV_RIB0 && id <= EV_RIB5)
    {
        loadnpc(NPC_STRANGER);
        npc = 1;
    }
    pick = showx(STR(title), P_HI, STR(text), nch);
    evp = ch;
    for (i = 0; i < pick; i++)
    {
        rd16();
        rd8();
        n = rd8();
        evp += n * 3 + 2;
        n = rd8();
        evp += n * 3 + 2;
    }
    rd16();
    pct = rd8();
    chain = 0;
    if (pct >= 100 || rnd(100) < pct)
    {
        ne = rd8();
        effects(ne);
        res = rd16();
    }
    else
    {
        ne = rd8();
        evp += ne * 3 + 2;
        ne = rd8();
        effects(ne);
        res = rd16();
    }
    if (res != 0xFFFF)
        say(STR(title), P_HI, STR(res));
    npc = 0;
    if (chain >= 200)
        afflict(chain - 200);
    else if (chain)
        runevent(chain - 1);
}

void randomevent(void)
{
    u16 tot, r, w;
    u8 i;
    tot = 0;
    for (i = 0; i < NEV; i++)
        if (i != lastev)
            tot += evweight(i);
    if (!tot)
        return;
    r = rnd(tot);
    for (i = 0; i < NEV; i++)
    {
        if (i == lastev)
            continue;
        w = evweight(i);
        if (r < w)
        {
            lastev = i;
            evp = EVB + EVOFF[i];
            evp++;
            if (rd8())
                magic++;
            runevent(i);
            return;
        }
        r -= w;
    }
}

/* ---------- hang tag class ---------- */
u8 quiz(void)
{
    u8 q[3], i, j, right, ord[3], t, pick;
    for (;;)
    {
        say(STR(FT_LNT1), P_HI, STR(FB_LNT1));
        say(STR(FT_LNT2), P_HI, STR(FB_LNT2));
        say(STR(FT_LNT3), P_HI, STR(FB_LNT3));
        q[0] = rnd(NQ);
        do
            q[1] = rnd(NQ);
        while (q[1] == q[0]);
        do
            q[2] = rnd(NQ);
        while (q[2] == q[0] || q[2] == q[1]);
        right = 0;
        for (i = 0; i < 3; i++)
        {
            ord[0] = 0;
            ord[1] = 1;
            ord[2] = 2;
            for (j = 2; j > 0; j--)
            {
                t = rnd(j + 1);
                pick = ord[j];
                ord[j] = ord[t];
                ord[t] = pick;
            }
            for (j = 0; j < 3; j++)
                optp[j] = STR(QA[q[i] * 3 + ord[j]]);
            sprintf(ttl, "Question %d of 3", i + 1);
            pick = showx(ttl, P_HI, STR(QQ[q[i]]), 3);
            optp[0] = pk(i < 2, "Next question", "See how you did");
            if (ord[pick] == 0)
            {
                right++;
                showx("That's right", P_GOOD, STR(QW[q[i]]), 1);
            }
            else
                showx("Not quite", P_BAD, STR(QW[q[i]]), 1);
        }
        if (right == 3)
        {
            tag = 1;
            addmo(80);
            say(STR(FT_PASS), P_GOOD, STR(FB_PASS));
            return 1;
        }
        opt(0, "Sit through it again");
        opt(1, "Leave without a tag");
        if (showx(STR(FT_FAIL), P_HI, STR(FB_FAIL), 2))
            return 0;
    }
}

u8 classhere(u8 t)
{
    const char *n;
    if (tag)
        return 0;
    n = STR(TNAME[t]);
    if (day < doy(2, 15))
        return 0;
    if (pre(n, "Damascus") || pre(n, "Harpers"))
        return 1;
    if (pre(n, "Monson") && day >= doy(6, 1) && day <= doy(10, 31))
        return 1;
    return 0;
}

/* ---------- towns ---------- */
u16 price(u8 t, u8 what)
{
    u8 r;
    r = TFL[t] & 3;
    if (what == 0)
        return r == 0 ? 14 : r == 1 ? 18 : 21;
    if (what == 1)
        return (TFL[t] & 32) ? 25 : 22;
    if (what == 2)
        return (TFL[t] & 32) ? 27 : 42;
    if (what == 3)
        return (TFL[t] & 32) ? 90 : 105;
    return 0;
}

u8 nexttown(void)
{
    u8 i;
    if (dir == 0)
    {
        for (i = 0; i < NTOWN; i++)
            if (TM[i] > pos && (TFL[i] & 3) != 2)
                return i;
    }
    else
    {
        for (i = NTOWN; i > 0; i--)
            if (TM[i - 1] < pos && (TFL[i - 1] & 3) != 2)
                return i - 1;
    }
    return 255;
}

void townnight(u8 t, u8 kind)
{
    /* kind 2 hostel, 3 motel, 4 work */
    if (kind != 4)
        pay(price(t, kind));
    ntown++;
    adden((kind == 3 ? 440 : kind == 4 ? 270 : 380) * AGEREC[age - 18] / 100);
    addhp((kind == 3 ? 80 : 60) * AGEREC[age - 18] / 100);
    addmo(kind == 3 ? 60 : kind == 4 ? 40 : 70);
    addbody(kind == 4 ? 50 : 30);
    heal(1);
    zeros++;
    lastsleep = 2;
    newday();
    if (kind != 3 && rnd(10000) < nororisk(2))
        afflict(4);
}

/* Returns 1 if the hiker slept in town. */
u8 intown(u8 t)
{
    u8 slept, ate, boxed, c, n, sp, i, doc;
    u8 act[9];
    char a[34], b[34], cc[34], d[34], e[34], f[34];
    sp = TFL[t] & 32;
    still(sp ? ST_WOODS : (TM[t] > 13000 ? ST_TOWN_N : ST_TOWN));
    slept = 0;
    ate = 0;
    boxed = 0;
    doc = 0;
    for (;;)
    {
        if (over != 255)
            return 1;
        n = 0;
        sprintf(a, "Food, 1 day ($%d)", price(t, 0));
        opt(n, a);
        act[n++] = 0;
        if (GSTOVE[gear] && fuel < 36)
        {
            sprintf(f, "Fuel, 12 boils ($%d)", (TFL[t] & 3) == 0 ? 8 : 10);
            opt(n, f);
            act[n++] = 10;
        }
        if (!ate)
        {
            sprintf(b, "%s ($%d)", pk(sp, "Family supper", "Big town meal"), price(t, 1));
            opt(n, b);
            act[n++] = 1;
        }
        if (!boxed)
        {
            opt(n, "Look in the hiker box");
            act[n++] = 5;
        }
        if (TFL[t] & 4)
        {
            sprintf(cc, "Hostel bunk ($%d)", price(t, 2));
            opt(n, cc);
            act[n++] = 2;
        }
        if (TFL[t] & 8)
        {
            sprintf(d, "%s ($%d)", pk(sp, "Private room", "Motel room"), price(t, 3));
            opt(n, d);
            act[n++] = 3;
        }
        if (TFL[t] & 4)
        {
            opt(n, pk(sp, "Garden work for a bunk", "Work for a bunk, free"));
            act[n++] = 4;
        }
        if (ncond && !doc)
        {
            opt(n, "See a doctor ($240)");
            act[n++] = 6;
        }
        if ((TFL[t] & 16) || (TFL[t] & 3) == 0)
        {
            sprintf(e, "New shoes ($%d)", GBOOT[gear] ? 230 : 140);
            opt(n, e);
            act[n++] = 7;
        }
        if (classhere(t))
        {
            opt(n, "Leave No Trace class");
            act[n++] = 8;
        }
        opt(n, pk(slept, "Hit the trail", "Hike out today"));
        act[n++] = 9;
        i = nexttown();
        if (i != 255 && i != t)
            sprintf(dyn, "Next store: %s, %d mi.\nShoes have %d miles left.", STR(TNAME[i]), (TM[i] > pos ? TM[i] - pos : pos - TM[i]) / 10, shoe);
        else
            sprintf(dyn, "Shoes have %d miles left.", shoe);
        ahint = n - 1;
        for (i = 0; i < n; i++)
        {
            if (act[i] == 6 && money > 400 && ncond)
                ahint = i;
            if (act[i] == 7 && shoe < 120 && money > 300)
                ahint = i;
            if (act[i] == 8 && rnd(2))
                ahint = i;
        }
        for (i = n; i > 0; i--)
        {
            if ((act[i - 1] == 2 || act[i - 1] == 4) && !slept && (en < 550 || mo < 450 || ncond))
                ahint = i - 1;
        }
        for (i = 0; i < n; i++)
            if (act[i] == 1 && money > 300)
                ahint = i;
        if (food < 60 && money > 40)
            ahint = 0;
        c = showx(STR(TNAME[t]), P_HI, dyn, n);
        msel = c;
        switch (act[c])
        {
        case 0:
            if (money >= price(t, 0) && food <= 130)
            {
                pay(price(t, 0));
                addfood(10);
            }
            break;
        case 1:
            if (money >= price(t, 1))
            {
                pay(price(t, 1));
                ate = 1;
                addbody(sp ? 130 : 90);
                adden(sp ? 90 : 60);
                addmo(sp ? 120 : 50);
                if (sp)
                    say("Supper at Woods Hole", P_GOOD, "Everyone stands in a circle on the grass and says what they are thankful for. Then there is bread straight from the oven.");
                msel = 0;
            }
            break;
        case 5:
            boxed = 1;
            if (rnd(100) < 72)
            {
                i = 1 + rnd(money < 60 ? 3 : 2);
                addfood(i * 10);
                sprintf(dyn, "%d day%s of oatmeal and mystery powder.", i, pk(i > 1, "s", ""));
            }
            else
                sprintf(dyn, "One tent stake and some old lentils. You leave them.");
            say("Hiker box", P_HI, dyn);
            msel = 0;
            break;
        case 2:
        case 3:
        case 4:
            if (act[c] == 4 || money >= price(t, act[c]))
            {
                if (!slept)
                {
                    hikedays++;
                    lastmi = pos > daystart ? pos - daystart : daystart - pos;
                }
                slept = 1;
                townnight(t, act[c]);
                if (over == 255 && sp && !woodsdone)
                {
                    woodsdone = 1;
                    runevent(EV_WOODS);
                }
                else if (over == 255 && act[c] != 4 && rnd(100) < 7)
                    runevent(EV_VORTEX);
                still(TFL[t] & 32 ? ST_WOODS : (TM[t] > 13000 ? ST_TOWN_N : ST_TOWN));
                sp = TFL[t] & 32;
                msel = 0;
            }
            break;
        case 6:
            if (money >= 240)
            {
                doc = 1;
                pay(240);
                for (i = 0; i < ncond; i++)
                    cday[i] = CDOC[cid[i]] ? 30 : cday[i] * 45 / 100;
                addhp(120);
                say("The doctor", P_GOOD, "A clinic, a long wait, and a prescription. You feel better already.");
            }
            break;
        case 7:
            if (money >= (GBOOT[gear] ? 230 : 140))
            {
                pay(GBOOT[gear] ? 230 : 140);
                shoe = GLIFE[gear];
                say("New shoes", P_GOOD, "You leave the old pair in the hiker box. Somebody will want them.");
            }
            break;
        case 8:
            quiz();
            still(TFL[t] & 32 ? ST_WOODS : (TM[t] > 13000 ? ST_TOWN_N : ST_TOWN));
            break;
        case 9:
            return slept;
        case 10:
            if (money >= 10)
            {
                pay((TFL[t] & 3) == 0 ? 8 : 10);
                fuel += 12;
            }
            break;
        }
    }
}

/* ---------- the day ---------- */
void showcamp(void)
{
    if (lastsleep == 2)
        return;
    still(lastsleep == 0 ? ST_CAMP_SHELTER : ST_CAMP_TENT);
}

void finishday(void)
{
    u16 mi;
    mi = pos > daystart ? pos - daystart : daystart - pos;
    lastmi = mi;
    if (mi > best)
        best = mi;
    hikedays++;
    mid = 0;
    {
        u16 e;
        e = PACEE[pace] * (112 - 14 * legs / 1000) / 100;
        if (wk == 5)
            e = e * 11 / 10;
        adden(-(s16)e);
    }
    legs = clampv(legs + (legs < 600 ? 15 : 7) * (mi > 108 ? 12 : mi * 10 / 90) / 10, 0, 1000);
    if (wk == 2 || wk == 3)
        addmo(-19);
    if (wk == 4)
        addmo(-15);
    if (wk == 0)
        addmo(6);
    if (rollharm())
        return;
    if (over != 255)
        return;
    night(0);
}

/* Warnings about Katahdin closing. */
void katwarn(void)
{
    u16 dd, need, days;
    u8 k;
    if (dir != 0)
        return;
    k = day >= doy(10, 1) ? 3 : day >= doy(9, 10) ? 2 : day >= doy(8, 15) ? 1 : 0;
    if (k <= warnk)
        return;
    warnk = k;
    days = kclose > day + 1 ? kclose - day : 1;
    dd = left10() / 10;
    need = left10() / days;
    if (need <= 70)
        return;
    sprintf(dyn, "Baxter State Park shuts the mountain when the snow comes, usually around October 15. You have %d miles to go, which is %d.%d a day.", dd, need / 10, need % 10);
    still(ST_CAMP_TENT);
    say(STR(FT_KWARN), P_BAD, dyn);
}

/* Walks the day. Stops for towns, landmarks and places along the way. */
void hikeday(void)
{
    u16 reach, stop, to, m, step;
    u8 kind, idx, i, t, c;
    if (!mid)
    {
        ml = estmiles() * (88 + rnd(25)) / 100;
        daystart = pos;
        mid = 1;
        walkscene();
        if (rnd(100) < 27)
        {
            randomevent();
            if (over != 255)
                return;
            walkscene();
        }
    }
    while (ml > 0 && over == 255)
    {
        reach = dir == 0 ? (pos + ml > target ? target : pos + ml) : (pos < ml + target ? target : pos - ml);
        stop = reach;
        kind = 0;
        idx = 0;
        for (i = 0; i < NTOWN; i++)
        {
            m = TM[i];
            if (bit(tseen, i))
                continue;
            if (dir == 0 ? (m > pos && m <= stop) : (m < pos && m >= stop))
            {
                stop = m;
                kind = 1;
                idx = i;
            }
        }
        for (i = 0; i < NLAND; i++)
        {
            m = LM[i];
            if (bit(lseen, i))
                continue;
            if (dir == 0 ? (m > pos && m <= stop) : (m < pos && m >= stop))
            {
                stop = m;
                kind = 2;
                idx = i;
            }
        }
        for (i = 0; i < NPLACE; i++)
        {
            m = PLM[i];
            if (bit(pseen, i) || (PLSG[i] == 1 && dir) || (PLSG[i] == -1 && !dir))
                continue;
            if (dir == 0 ? (m > pos && m <= stop) : (m < pos && m >= stop))
            {
                stop = m;
                kind = 3;
                idx = i;
            }
        }
        /* walk there */
        walkscene();
        walking = 1;
        t = 0;
        step = (padsCurrent(0) & KEY_B) ? 4 : 1;
        while (pos != stop)
        {
            frame();
            step = (padsCurrent(0) & (KEY_B | KEY_Y)) ? 4 : 1;
            to = dir == 0 ? (pos + step > stop ? stop : pos + step) : (pos < stop + step ? stop : pos - step);
            m = to > pos ? to - pos : pos - to;
            pos = to;
            ml = ml > m ? ml - m : 0;
            walked += m;
            shoe = shoe > 0 ? (shoe * 10 > m ? shoe - (m + 5) / 10 : 0) : 0;
            t++;
            if ((t & 3) == 0)
                status();
        }
        walking = 0;
        status();
        if (pos == target)
        {
            if (dir == 0)
            {
                over = 0;
                return;
            }
            over = 0;
            return;
        }
        if (kind == 1)
        {
            setbit(tseen, idx);
            if (TFL[idx] & 32)
            {
                still(ST_WOODS);
                sprintf(dyn, "A gravel road, and a hand-painted sign for Woods Hole Hostel, half a mile down the hill: an 1880s chestnut-log cabin, a bunkhouse, a garden, and supper that everyone eats together.");
            }
            else
            {
                sprintf(dyn, "You come out at %s. %s", STR(TAT[idx]), pk(TOFF[idx] > 10, "Town is a hitch away.", "Town is close by."));
            }
            opt(0, "Go into town");
            opt(1, "Keep hiking");
            ahint = (food < 70 || en < 450 || ncond || shoe < 120) ? 0 : 1;
            c = showx(STR(TNAME[idx]), P_HI, dyn, 2);
            if (c == 0)
            {
                if (intown(idx))
                {
                    mid = 0;
                    return;
                }
                ml = ml / 2;
            }
        }
        else if (kind == 2)
        {
            setbit(lseen, idx);
            addmo(50);
            still(ST_V0 + idx);
            optp[0] = "Walk on";
            showx(STR(LNAME[idx]), P_HI, STR(LTEXT[idx]), 1);
        }
        else if (kind == 3)
        {
            setbit(pseen, idx);
            if (day >= PLD0[idx] && day <= PLD1[idx])
            {
                if (PLEV[idx] == EV_BAXTER)
                {
                    still(ST_SUMMIT);
                    waitf = 0;
                    runevent(EV_BAXTER);
                    if (waitf)
                    {
                        clrbit(pseen, idx);
                        mid = 0;
                        lastmi = 0;
                        night(1);
                        return;
                    }
                    if (wk >= 2 && wk <= 4 && rnd(100) < 35)
                    {
                        addhp(-180);
                        addmo(-40);
                        say("Turned back", P_BAD, "At the Gateway the rocks are glazed and you can't see your feet. You turn back, cold through. Tomorrow.");
                        clrbit(pseen, idx);
                        mid = 0;
                        night(1);
                        return;
                    }
                    walked += left10();
                    pos = target;
                    over = 0;
                    return;
                }
                runevent(PLEV[idx]);
            }
        }
        if (over != 255)
            return;
    }
    if (over == 255)
        finishday();
}

void campmenu(void)
{
    u8 c, i, v;
    char ws[30], mi[34], cs[34];
    for (;;)
    {
        if (over != 255)
            return;
        katwarn();
        showcamp();
        datestr(ws, day);
        sprintf(ttl, "%s", STR(STATEN[STATEI[bucket()]]));
        sprintf(ws, "%s, %d/%d", WXN[wk], hi, lo);
        if (hikedays)
            sprintf(mi, "\n%d.%d miles yesterday. %s", lastmi / 10, lastmi % 10, pk(lastsleep == 0, "Shelter.", pk(lastsleep == 2, "Town.", "Camped.")));
        else
            mi[0] = 0;
        cs[0] = 0;
        if (ncond)
            sprintf(cs, "\n%s, %d more days.", STR(CNAME[cid[0]]), (cday[0] + 9) / 10);
        i = nexttown();
        if (i != 255)
            sprintf(dyn, "%s.%s%s\n%s: %d mi", ws, mi, cs, STR(TNAME[i]), (TM[i] > pos ? TM[i] - pos : pos - TM[i]) / 10);
        else
            sprintf(dyn, "%s.%s%s\nThe end: %d mi", ws, mi, cs, left10() / 10);
        sprintf(line, "Pace: %s", PACEN[pace]);
        opt(0, "Hike");
        sprintf(ws, "Pace: %s", PACEN[pace]);
        opt(1, ws);
        sprintf(mi, "Food: %s", FOODN[ration]);
        opt(2, mi);
        opt(3, pk(sleep, "Nights: tent", "Nights: shelter"));
        opt(4, "Take a zero day");
        ahint = 0;
        if (en < 250 && food > 20)
            ahint = 4;
        if (autoplay && pace != 1 && legs > 300)
            ahint = 1;
        v = showx(ttl, P_HI, dyn, 5);
        if (v == 0)
            return;
        msel = v;
        if (v == 1)
            pace = (pace + 1) % 3;
        if (v == 2)
            ration = (ration + 1) % 3;
        if (v == 3)
            sleep = !sleep;
        if (v == 4)
        {
            zeros++;
            lastmi = 0;
            adden(160);
            addmo(wk == 0 ? 5 : -10);
            legs = clampv(legs - 5, 0, 1000);
            night(1);
            msel = 0;
        }
    }
}

u16 score(void)
{
    u16 v;
    v = walked / 44 * 10 + (walked % 44) * 10 / 44;
    if (over == 0)
    {
        v += 3000 + (hp + mo) / 1 + (money > 5000 ? 5000 : money) / 5;
        if (day - start < 200)
            v += (200 - (day - start)) * 12;
    }
    return v;
}

void ending(void)
{
    u8 e;
    char m[12];
    e = over;
    if (e == 0 && dir == 1)
        e = 7;
    if (e == 0 || e == 7)
        still(dir == 0 ? ST_SUMMIT : ST_SPRINGER);
    else
        still(ST_CAMP_TENT);
    say(STR(ENDT[e]), e == 0 || e == 7 ? P_GOOD : P_BAD, STR(ENDB[e]));
    moneystr(m, spent);
    sprintf(dyn, "%d.%d miles in %d days, %d of them zeros.\nLongest day: %d.%d miles.\nNights: %d shelter, %d camp, %d town.\nSpent %s. Trail magic %d times.\n%s\nScore: %d", walked / 10, walked % 10, day - start + 1, zeros, best / 10, best % 10, nshel, ntent, ntown, m, magic, pk(tag, "Hang tag: yes.", "Hang tag: no. They noticed."), score());
    optp[0] = "Plan another hike";
    showx(pk(over == 0, "Summit", "Your hike"), P_HI, dyn, 1);
}

/* ---------- setup ---------- */
u8 number(const char *title, const char *body, u8 v, u8 lo_, u8 hi_)
{
    u16 k;
    for (;;)
    {
        tclear();
        tput(2, 18, title, P_HI);
        {
            u8 row = 19;
            page(body, &row);
        }
        sprintf(line, "< %d >", v);
        tput(13, 25, line, P_HI);
        tput(2, 26, "LEFT/RIGHT, then A", P_DIM);
        k = waitkey(KEY_A | KEY_START | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R);
        if (k & (KEY_A | KEY_START))
            return v;
        if ((k & KEY_LEFT) && v > lo_)
            v--;
        if ((k & KEY_RIGHT) && v < hi_)
            v++;
        if ((k & KEY_L) && v >= lo_ + 10)
            v -= 10;
        if ((k & KEY_R) && v + 10 <= hi_)
            v += 10;
    }
}

u16 pickdate(u16 d)
{
    u16 k;
    char m[12];
    for (;;)
    {
        tclear();
        tput(2, 18, "When do you start?", P_HI);
        tput(2, 19, "Most northbounders leave in", P_TEXT);
        tput(2, 20, "March. Southbounders wait for", P_TEXT);
        tput(2, 21, "Katahdin to open in June.", P_TEXT);
        datestr(m, d);
        sprintf(line, "< %s, 2027 >", m);
        tput(8, 24, line, P_HI);
        tput(2, 26, "L/R a day, L/R buttons a week", P_DIM);
        k = waitkey(KEY_A | KEY_START | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R);
        if (k & (KEY_A | KEY_START))
            return d;
        if ((k & KEY_LEFT) && d > 0)
            d--;
        if ((k & KEY_RIGHT) && d < doy(10, 31))
            d++;
        if ((k & KEY_L) && d >= 7)
            d -= 7;
        if ((k & KEY_R) && d + 7 <= doy(10, 31))
            d += 7;
    }
}

void pickhiker(void)
{
    u16 k;
    u8 i;
    setScreenOff();
    for (i = 0; i < 3; i++)
    {
        dmaCopyVram(LOOKP[i * 2], OBJ_T + i * 128 * 16, 2048);
        dmaCopyCGram(LOOKP[i * 2 + 1], 128 + i * 16, 32);
    }
    setBrightness(15);
    showstat = 0;
    tclear();
    tput(2, 18, "Who is hiking?", P_HI);
    tput(2, 19, "Pick your hiker with LEFT", P_TEXT);
    tput(2, 20, "and RIGHT, then press A.", P_TEXT);
    hiker_on = 0;
    crewshown = 0;
    for (;;)
    {
        anim++;
        for (i = 0; i < 3; i++)
        {
            oamSet(20 + i * 4, 57 + i * 48, 74, 3, 0, 0, i * 128 + (i == look ? ((anim >> 3) & 3) * 4 : 0), i);
            oamSetEx(20 + i * 4, OBJ_LARGE, OBJ_SHOW);
        }
        frame();
        k = padsDown(0);
        if ((k & KEY_LEFT) && look > 0)
            look--;
        if ((k & KEY_RIGHT) && look < 2)
            look++;
        if (k & (KEY_A | KEY_START))
            break;
    }
    for (i = 0; i < 3; i++)
        oamSetVisible(20 + i * 4, OBJ_HIDE);
    setScreenOff();
    loadlook();
    setBrightness(15);
    hiker_on = 1;
}

void reset(void)
{
    u8 i;
    over = 255;
    mid = 0;
    hp = 1000;
    en = 900;
    mo = 840;
    body = 1000;
    pace = 0;
    ration = 1;
    sleep = 1;
    tag = 0;
    friends = 0;
    crew = 0;
    left = 0;
    met = 0;
    vow = 0;
    crumb = 0;
    vet = 0;
    warnq = 0;
    warnk = 0;
    walked = 0;
    best = 0;
    lastmi = 0;
    hikedays = 0;
    zeros = 0;
    magic = 0;
    ribs = 0;
    ills = 0;
    nshel = 0;
    ntent = 0;
    ntown = 0;
    ncond = 0;
    snow = 0;
    drift = 0;
    driftto = 0;
    lastev = 255;
    lastsleep = 1;
    spent = 0;
    npc = 0;
    crewshown = 0;
    for (i = 0; i < 8; i++)
        tseen[i] = 0;
    for (i = 0; i < 3; i++)
        lseen[i] = 0;
    pseen[0] = 0;
    pseen[1] = 0;
    woodsdone = 0;
}

u8 setup(void)
{
    u8 c;
    u16 d;
    s16 m;
    reset();
    showstat = 0;
    age = number("How old are you?", "Older hikers start with more money and walk a little slower. Younger ones heal faster.", 28, 18, 80);
    opt(0, "North from Georgia");
    opt(1, "South from Maine");
    dir = showx("Which way?", P_HI, "Most thru-hikers start at Springer Mountain and walk north to Katahdin.", 2);
    d = pickdate(dir ? doy(6, 10) : doy(3, 15));
    for (c = 0; c < 4; c++)
    {
        optsi[c] = GCOST[c];
    }
    {
        char a[34], b[34], e[34], f[34];
        sprintf(a, "%s, $%d", STR(GNAME[0]), GCOST[0]);
        sprintf(b, "%s, $%d", STR(GNAME[1]), GCOST[1]);
        sprintf(e, "%s, $%d", STR(GNAME[2]), GCOST[2]);
        sprintf(f, "%s, $%d", STR(GNAME[3]), GCOST[3]);
        opt(0, a);
        opt(1, b);
        opt(2, e);
        opt(3, f);
        msel = 1;
        gear = showx("Your gear", P_HI, "Bargain bin is heavy. Sensible is what most carry. Ultralight costs more. Cold weather is for snow.", 4);
    }
    pickhiker();
    start = d;
    day = d;
    rs = (ticks * 31 + nscroll + d) | 1;
    xr();
    xr();
    kopen = doy(5, 26) + rnd(13);
    kclose = doy(10, 12) + rnd(9);
    food = dir ? 90 : 50;
    fuel = GSTOVE[gear] ? 12 : 0;
    m = AGEMONEY[age - 18] - GCOST[gear] - food / 10 * 14 - (GSTOVE[gear] ? 8 : 0);
    money = m;
    spent = GCOST[gear];
    legs = clampv(140 - (age - 30) * 12 / 10, 40, 150);
    shoe = GLIFE[gear];
    pos = dir ? LEN : 0;
    target = dir ? 0 : LEN;
    sprflip = dir;
    weather();
    showstat = 1;
    if (dir == 0 && d >= doy(2, 15) && d <= doy(4, 15))
    {
        opt(0, "Sit down for the class");
        opt(1, "Skip it and start hiking");
        if (showx(STR(FT_AMIC), P_HI, STR(FB_AMIC), 2) == 0)
        {
            if (!quiz())
                say(STR(FT_NOCLASS), P_HI, STR(FB_NOCLASS));
        }
        else
            say(STR(FT_NOCLASS), P_HI, STR(FB_NOCLASS));
    }
    if (dir == 1 && day < kopen)
    {
        c = kopen - day;
        pay(c * 45);
        day = kopen;
        weather();
        still(ST_CAMP_TENT);
        sprintf(dyn, "Snow is hanging on near the summit. You wait %d days in a Millinocket hostel at $45 a night before the gate opens.", c);
        say(STR(FT_KWAIT), P_HI, dyn);
    }
    still(dir ? ST_SUMMIT : ST_SPRINGER);
    if (dir)
        say(STR(FT_START_S), P_HI, STR(FB_START_S));
    else
        say(STR(FT_START_N), P_HI, STR(FB_START_N));
    return 1;
}

/* ---------- title ---------- */
void titlescreen(void)
{
    u8 c, row;
    u16 k;
    showstat = 0;
    sprflip = 0;
    nscroll = 0;
    if (stillon || sceneset != V_SPRING)
    {
        fadeout();
        loadwalk(V_SPRING);
        fadein();
    }
    look = 0;
    setScreenOff();
    loadlook();
    setBrightness(15);
    tag = 0;
    crewshown = 0;
    for (;;)
    {
        walking = 1;
        hiker_on = 1;
        tclear();
        tput(2, 16, "FOURTEEN STATES", P_HI);
        tput(2, 17, "2,197.9 miles on the", P_TEXT);
        tput(2, 18, "Appalachian Trail", P_TEXT);
        tput(2, 20, "A thru-hike in the spirit of", P_DIM);
        tput(2, 21, "the old trail games.", P_DIM);
        tput(2, 26, "bradploeger.com", P_DIM);
        c = 0;
        for (;;)
        {
            frame();
            c++;
            tput(2, 24, pk(c & 32, "           ", "Press START"), P_HI);
            k = padsDown(0);
            if (k & (KEY_START | KEY_A))
                break;
        }
        walking = 0;
        opt(0, "Start a hike");
        opt(1, "Remembering Helene");
        opt(2, "About the game");
        c = showx("FOURTEEN STATES", P_HI, "", 3);
        if (c == 0)
            return;
        if (c == 1)
        {
            still(ST_MEMORIAL);
            say(STR(FT_HELENE), P_HI, STR(FB_HELENE));
            fadeout();
            loadwalk(V_SPRING);
            fadein();
        }
        if (c == 2)
            say(STR(FT_ABOUT), P_HI, STR(FB_ABOUT));
    }
}

int main(void)
{
    dmaCopyVram(&font_pic, FONT_T, 102 * 16);
    dmaCopyCGram((u8 *)TXTPAL, 0, 40);
    oamInitGfxSet(LOOKP[0], 4096, LOOKP[1], 32, 0, OBJ_T, OBJ_SIZE16_L32);
    bgSetGfxPtr(0, NEAR_T);
    bgSetMapPtr(0, NEAR_M, SC_64x32);
    bgSetGfxPtr(1, FAR_T);
    bgSetGfxPtr(2, FONT_T);
    bgSetMapPtr(2, TXT_M, SC_32x32);
    setMode(BG_MODE1, BG3_MODE1_PRIORITY_HIGH);
    rs = 0xACE1;
    sceneset = 255;
    loadwalk(V_SPRING);
    tclear();
    dmaCopyVram((u8 *)tbuf, TXT_M, 896);
    {
        u16 z[32];
        u8 i;
        for (i = 0; i < 32; i++)
            z[i] = 101;
        for (i = 0; i < 14; i++)
            dmaCopyVram((u8 *)z, TXT_M + i * 32, 64);
    }
    setScreenOn();
    for (;;)
    {
        titlescreen();
        setup();
        while (over == 255)
        {
            campmenu();
            if (over != 255)
                break;
            hikeday();
            while (mid && over == 255)
                hikeday();
        }
        ending();
    }
    return 0;
}
