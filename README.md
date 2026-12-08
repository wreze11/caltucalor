# Caltucalor – kapesní kalkulačka

Instalační stránka kalkulačky Caltucalor (ESP32-S3): https://wreze11.github.io/caltucalor/

Stránka `index.html` nahraje program do kalkulačky přes USB přímo z Chrome / Edge pomocí
[ESP Web Tools](https://github.com/esphome/esp-web-tools) (Apache 2.0, ve složce `esp-web-tools`).
Program je pro desku Seeed XIAO ESP32S3 a hlavní displej ST7789:

- `firmware/<verze>/dotyk/` – klávesnice na druhém, dotykovém displeji (od verze 8.1 jediná vydávaná),
- `firmware/<verze>/web/` – klávesnice na webové stránce v mobilu přes Wi-Fi kalkulačky (naposled 8.0).

Každá má svůj `manifest.json`. Od verze 8.6 má dotyková verze i `manifest-kalkulacka.json` – jen program
kalkulačky bez Dooma (oddíly `doom` a `wad` se nepřepíšou); který manifest se použije, vybírá stránka
v kroku „Vyber, co nahrát“. Starší verze 6.x jsou ve `firmware/<verze>/xiao/` (jen klávesnice v mobilu).
Návod (součástky, zapojení obou verzí, baterie, instalace, první spuštění) je v `caltucalor-navod.pdf`.
Písmo [Inter](https://rsms.me/inter/) (SIL OFL 1.1) je ve složce `fonts`.
Ve složce `demo` je kód kalkulačky přeložený do WebAssembly – živá ukázka nahoře na stránce.
I v ukázce je skrytou hrou Doom: `demo/doom.wasm` (zdroj ve [`doom/web`](doom/web)), data hry si stránka
stáhne až při spuštění; uložené hry zůstanou v prohlížeči.

Ve složce [`doom`](doom) je zdrojový kód skryté hry **Doom** (PlatformIO projekt, engine
[doomgeneric](https://github.com/ozkl/doomgeneric), GNU GPL v2) – i jako zip
`doom/caltucalor-doom-zdroj.zip`. Data hry (DOOM1.WAD, shareware © id Software) jsou ve
`firmware/doom/doom1.wad`, přeložená hra ve `firmware/<verze>/dotyk/doom.bin`.
