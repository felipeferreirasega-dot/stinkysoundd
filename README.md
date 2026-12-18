# StinkySound (VST3 / AU / Standalone) — JUCE 8

Fuzz/distorção caótica com gerador de ruído, pitch shifter no ramo de ruído e sub-oitavas.

## Build
Requisitos: CMake >= 3.22, compilador C++17 (MSVC 2022 / Xcode / GCC), git.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

O JUCE 8.0.4 é baixado automaticamente (FetchContent). Os plugins são copiados para as pastas
padrão do sistema ao final do build (COPY_PLUGIN_AFTER_BUILD). Binários em build/StinkySound_artefacts/.
Linux: instale libasound2-dev libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev libfreetype-dev libfontconfig1-dev.
AU só compila no macOS. Para distribuir: assinar/notarizar (macOS).

## Parâmetros
input, gate, blend, output, chaos, panic, speed, rise, pitch, oct1, oct2, bypass (todos automatizáveis via APVTS).

## Presets
Salvos em <AppData>/StinkySound/Presets/*.stinky (XML do APVTS). "Default Preset" restaura os padrões.
