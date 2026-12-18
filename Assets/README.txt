Assets (opcional)
-----------------
A GUI atual é 100% vetorial (desenhada em código), então o plugin compila sem nenhum asset.
Para usar imagens da referência visual:
  1. Coloque aqui: background.png (400x600 ou 800x1200), knob_filmstrip.png, footswitch_on/off.png
  2. Descomente juce_add_binary_data no CMakeLists.txt
  3. Em PluginEditor.cpp, substitua buildBackground() por
     bg = juce::ImageCache::getFromMemory(BinaryData::background_png, BinaryData::background_pngSize);
  4. Para knobs em filmstrip, sobrescreva drawRotarySlider em StinkyLookAndFeel.h
     e desenhe o frame (int)(pos*(numFrames-1)) do PNG.
Fonte grunge: embuta um .ttf via BinaryData e use juce::Typeface::createSystemTypefaceFor(...)
em StinkyLookAndFeel::grunge().
