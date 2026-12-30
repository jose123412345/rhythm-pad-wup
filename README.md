# Rhythm Pad — Wii U GamePad

Aplicación **nativa .wup** para Wii U GamePad WUP-010 con wup-homebrew 2.10.1. No es una aplicación para instalar en la consola Wii U ni un sitio web. No necesita Internet para funcionar.

- Izquierda: temporizador independiente de 00:01 a 99:59. Ajuste de minutos y segundos, inicio, pausa, reinicio y aviso sonoro.
- Derecha: metrónomo de 30–300 BPM, compás de 1–8 tiempos, acento del primer tiempo, indicador visual, Tap Tempo, inicio/parada y silencio. El deslizador de volumen del GamePad sigue funcionando.
- Pueden correr a la vez. La temporización utiliza el reloj monotónico; no depende del número de fotogramas dibujados.

## Instalar en el GamePad

1. Instala/actualiza el [Homebrew Menu](https://github.com/ravensclawx/wup-homebrew) a la versión 2.10.1. El proyecto genera una app, no modifica firmware.
2. En GitHub, entra en **Actions**, abre la última ejecución correcta de **Build Wii U GamePad app** y descarga el artefacto `rhythm-pad-wup`. Descomprímelo.
3. En el propio GamePad abre el menú homebrew. Con File Sharing (FTP) copia `rhythm_pad.wup` a `/apps/` (o utiliza Netloader con el botón Y y `wuplink.py` del SDK).
4. Abre Rhythm Pad desde el menú.

## Controles
- Pantalla táctil: todos los botones.
- Izquierda/derecha: elegir panel; A: iniciar o pausar; B: salir.
- Arriba/abajo: ±1 min o ±1 BPM; L/R: ±15 s o ±1 BPM.
- X: reiniciar temporizador o Tap Tempo; Y: reiniciar temporizador o silenciar metrónomo.

## Compilación local
Instalar LLVM (clang, lld, llvm), Python 3, Pillow, Meson, Ninja y Git.
```sh
git clone --branch v2.10.1 --depth 1 https://github.com/ravensclawx/wup-homebrew.git ../wup-homebrew
python3 -m pip install pillow meson ninja
python3 ../wup-homebrew/libwup/tools/wupbuild.py .
```
Resultado: `build/apps/rhythm_pad.wup`.

Pruebas del reloj y la lógica (sin hardware):
```sh
cc -std=c11 -Wall -Wextra -Werror tests/clock_test.c -o /tmp/clock-test
/tmp/clock-test
```
La latencia y el audio reales deben validarse en un GamePad. No se incluyen firmware de Nintendo ni archivos extraídos de una consola.

Licencia GPL-3.0-or-later, en consonancia con libwup.
