# VoxTube - вокальный канал (VST3 для FL Studio)

De-esser, компрессор с параллельным миксом, EQ в стиле Pultec/Tube-Tech, ламповая сатурация,
VU-метр. Нулевая задержка. Модели вдохновлены классическими ламповыми приборами,
это не точные копии конкретного железа.

## Сборка через GitHub
Загрузите содержимое этой папки в репозиторий (с заменой файлов), вкладка Actions соберёт
VST3, готовый плагин лежит в Artifacts. Папку VoxTube.vst3 скопируйте в
C:\Program Files\Common Files\VST3, затем в FL Studio: Options > Manage plugins > Find installed plugins.

## Цепочка сигнала
Input > Low Cut > [EQ pre] > De-Esser > Compressor (Parallel Mix) > [EQ post] > Saturation > Output

## Блоки
- De-Esser: Freq 3-10 кГц, Amount.
- Compressor: Threshold, Ratio 2:1-10:1, Attack 0.5-300 мс, Release 50 мс-5 с, Gain 0-30 дБ,
  Auto Gain, Sidechain Filter. Select: fixed (автоматический релиз, зависит от материала),
  fix./man. (быстрая фиксированная атака, ручной релиз), manual.
- Parallel Mix: dry/comp в реальном времени (0 % = чистый сигнал, 100 % = только сжатый).
- EQ: LF (20/30/60/100 Гц, Boost + Atten одновременно дают горб и провал), Mid (200 Гц-8 кГц, +-12 дБ),
  HF Boost (3-16 кГц, Bandwidth), HF Atten (5/10/20 кГц). Position: до или после компрессора.
- Saturation: Drive, Character (odd = нечётные гармоники, even = чётные). Anti-aliasing (ADAA).
- Meter: Input / Compression (GR) / Output. 5 заводских пресетов (переключаются в хосте).
