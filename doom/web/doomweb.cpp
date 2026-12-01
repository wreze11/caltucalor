// doomweb.cpp – Doom z kalkulačky Caltucalor v ukázce na webu (WebAssembly, wasm32-wasi, reactor)
//
// Engine (doomgeneric) a ovládání na displeji klávesnice (doomport, DoomPad) jsou stejné jako
// v kalkulačce; tohle je jen "deska" místo ESP32: čas, oba displeje jako obrázky v paměti, dotyky
// a klávesy z prohlížeče. Licence: GPL v2 (jako Doom).
//
// Čas běží "na přání": Doom čeká na další tik přes platSleep a ten jen posune hodiny (g_now).
// Stránka volá doom_tick(), dokud hodiny Doomu nedoženou skutečný čas. Snímky, které Doom nakreslí
// v jednom volání (třeba "roztékání" obrazu při přechodu), si stránka přehraje postupně podle
// jejich času (doom_present).
//
// Pro stránku (index.html):
//   doom_wad(len)          – místo pro doom1.wad (stránka ho tam zkopíruje)
//   doom_prepare()         – WAD je na místě: 1 = ok (na klávesnici "NACITAM…"), 0 = vadný WAD
//   doom_start()           – spustit Doom (pár set ms)
//   doom_tick()            – jeden krok hry; doom_now() = hodiny Doomu (ms)
//   doom_touch(i, down, x, y) – prst i (0–3) na displeji klávesnice (320 x 240)
//   doom_key(pressed, key) – klávesa z počítače (kódy Doomu, doomkeys.h)
//   doom_top() / doom_kb() / doom_kb_version() – obraz displejů (RGB565, 320 x 240)
// Stránka dodává (modul "env"):
//   doom_present(ms)       – v doom_top() je hotový snímek z času ms
//   doom_exit(kind)        – konec (0 = zpátky do kalkulačky, 1 = chyba); vyhodí výjimku v JS,
//                            instance Doomu se zahodí
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "doomport.h"

extern "C" {
#include "doomgeneric.h"
int DG_GetKey_pad(int* pressed, unsigned char* key); // DG_GetKey z doomport.cpp (přejmenovaná v build.sh)
}

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
#define IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(#name)))

IMPORT(doom_present) void jsPresent(uint32_t ms);
IMPORT(doom_exit) void jsExit(int kind);

#define DOOM_VERSION "7.9"

namespace {

const int W = 320, H = 240;
uint32_t g_now = 1;
uint16_t g_top[W * H];
uint16_t g_kb[W * H];
uint32_t g_kbVersion = 0;
uint8_t* g_wad = nullptr;
size_t g_wadLen = 0;
bool g_started = false;

struct Touch
{
    bool down;
    int x, y;
};
Touch g_touch[4];

struct Key
{
    uint8_t pressed, key;
};
Key g_keys[64];
int g_keyHead = 0, g_keyTail = 0;

[[noreturn]] void leave(int kind)
{
    jsExit(kind); // (v JS vyhodí výjimku – sem se už nevrátí)
    abort();
}

} // namespace

// ---------------------------------------------------------------- platforma pro doomport
namespace dp {

uint32_t platMs() { return g_now; }
void platSleep(uint32_t ms) { g_now += ms ? ms : 1; }

int platTouch(Point* pts, int max)
{
    int n = 0;
    for (int i = 0; i < 4 && n < max; i++)
        if (g_touch[i].down)
        {
            pts[n].x = g_touch[i].x;
            pts[n].y = g_touch[i].y;
            n++;
        }
    return n;
}

void platFrame(const uint8_t* px, int w, int h, const uint16_t* lut)
{
    // obraz 320 x 200 doprostřed hlavního displeje (nahoře a dole 20 px černá) – jako v kalkulačce
    const int top = H > h ? (H - h) / 2 : 0;
    const int rows = h < H ? h : H, cols = w < W ? w : W;
    for (int y = 0; y < rows; y++)
    {
        const uint8_t* s = px + (size_t)y * w;
        uint16_t* d = g_top + (size_t)(top + y) * W;
        for (int x = 0; x < cols; x++) d[x] = lut[s[x]];
    }
    jsPresent(g_now);
}

void platKbRect(const uint16_t*, int, const Rect&) { g_kbVersion++; }

void platQuit()
{
    pad().message("DOOM", "ZPET DO KALKULACKY...");
    g_kbVersion++;
    leave(0);
}

void platError(const char* msg)
{
    static char text[200];
    snprintf(text, sizeof(text), "%s  (DOOM %s)", msg, DOOM_VERSION);
    printf("CHYBA DOOMU: %s\n", text);
    fflush(stdout);
    if (wad().valid()) pad().message("CHYBA DOOMU", text);
    g_kbVersion++;
    leave(1);
}

void* platAllocZone(int size) { return malloc((size_t)size); }
void* platAllocVideo(int size) { return malloc((size_t)size); }
const char* platConfigDir() { return "/sav/"; } // (stránka ukládá soubory z /sav/ do prohlížeče)

} // namespace dp

// ---------------------------------------------------------------- klávesnice počítače
extern "C" int DG_GetKey(int* pressed, unsigned char* key)
{
    if (g_keyHead != g_keyTail)
    {
        *pressed = g_keys[g_keyHead].pressed;
        *key = g_keys[g_keyHead].key;
        g_keyHead = (g_keyHead + 1) % 64;
        return 1;
    }
    return DG_GetKey_pad(pressed, key);
}

// ---------------------------------------------------------------- pro stránku
EXPORT(doom_wad) uint8_t* doom_wad(int len)
{
    free(g_wad);
    g_wad = (uint8_t*)malloc((size_t)len);
    g_wadLen = g_wad ? (size_t)len : 0;
    return g_wad;
}

EXPORT(doom_prepare) int doom_prepare()
{
    dp::setWad(g_wad, g_wadLen);
    if (!dp::wad().valid()) return 0;
    dp::pad().begin(W, H, g_kb, &dp::wad());
    dp::pad().message("DOOM " DOOM_VERSION, "NACITAM...");
    g_kbVersion++;
    return 1;
}

EXPORT(doom_start) void doom_start()
{
    if (g_started) return;
    g_started = true;
    dp::begin(g_wad, g_wadLen, W, H, g_kb, false);
    static char* args[] = {(char*)"doom", (char*)"-iwad", (char*)"doom1.wad", (char*)"-nogui", (char*)"-mb", (char*)"6", nullptr};
    doomgeneric_Create(6, args);
}

EXPORT(doom_tick) void doom_tick()
{
    if (g_started) doomgeneric_Tick();
}

EXPORT(doom_now) uint32_t doom_now() { return g_now; }

EXPORT(doom_touch) void doom_touch(int i, int down, int x, int y)
{
    if (i < 0 || i >= 4) return;
    g_touch[i].down = down != 0;
    g_touch[i].x = x < 0 ? 0 : (x >= W ? W - 1 : x);
    g_touch[i].y = y < 0 ? 0 : (y >= H ? H - 1 : y);
}

EXPORT(doom_key) void doom_key(int pressed, int key)
{
    const int next = (g_keyTail + 1) % 64;
    if (next == g_keyHead || key <= 0 || key > 255) return;
    g_keys[g_keyTail].pressed = pressed ? 1 : 0;
    g_keys[g_keyTail].key = (uint8_t)key;
    g_keyTail = next;
}

EXPORT(doom_top) uint16_t* doom_top() { return g_top; }
EXPORT(doom_kb) uint16_t* doom_kb() { return g_kb; }
EXPORT(doom_kb_version) uint32_t doom_kb_version() { return g_kbVersion; }

// (obal pro I_AtExit – viz build.sh)
extern "C" int G_CheckDemoStatus(void);
extern "C" void DGW_CheckDemoStatus(void) { G_CheckDemoStatus(); }
