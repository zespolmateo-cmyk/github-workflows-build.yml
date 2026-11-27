# Mateo 1073

Przedwzmacniacz mikrofonowy + korektor w stylu klasycznego modułu 1073. VST3, Windows 64-bit.
Drewniana obudowa, szaroniebieskie panele, nowoczesne gałki.

## Budowanie na GitHubie (jak Mateo Delay)

1. Utwórz nowe repozytorium, np. `Mateo1073`.
2. **Add file → Upload files** – przeciągnij te pliki (wszystkie leżą luzem, bez podfolderów):
   `CMakeLists.txt`, `PluginProcessor.cpp`, `PluginProcessor.h`, `PluginEditor.cpp`, `PluginEditor.h`
   → **Commit changes**.
3. **Add file → Create new file**, nazwa: `.github/workflows/build.yml`, wklej zawartość pliku
   `build.yml` z folderu `.github/workflows` → **Commit changes**.
4. Zakładka **Actions** → poczekaj na zielony ptaszek → na dole **Artifacts** → `Mateo-1073-VST3-Win64`.
5. Folder `Mateo 1073.vst3` skopiuj do `C:\Program Files\Common Files\VST3`.

Lokalnie (Visual Studio): uruchom `build.bat`.

## Kontrolki

| Kontrolka | Działanie |
|-----------|-----------|
| Gain (czerwona) | LINE −20…+10 dB lub MIC 30…80 (skokowo co 5). Na MIC mocniejsze nasycenie transformatora |
| MIC Z | LO = trochę więcej dołu, HI = trochę więcej powietrza |
| PAD | −20 dB na wejściu |
| HIGH 12 kHz | półka ±16 dB |
| HIGH PASS | OFF / 50 / 80 / 160 / 300 Hz, 18 dB/okt |
| MID kHz + MID dB | 0.36 / 0.7 / 1.6 / 3.2 / 4.8 / 7.2 kHz, ±18 dB |
| LOW Hz + LOW dB | OFF / 35 / 60 / 110 / 220 Hz, półka ±16 dB |
| EQL | włącza/wyłącza korektor |
| PHASE | odwrócenie fazy |
| Suwak | tłumik +10 dB … ∞ (z miernikiem wyjścia) |
| OUTPUT | −24…+12 dB |
| POWER | OFF = bypass |

Przetwarzanie z 2× nadpróbkowaniem. Podwójne kliknięcie na gałce EQ / suwaku = powrót do 0 dB.
