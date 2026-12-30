# Rhythm Pad — Wii U GamePad

Aplicación **nativa .wup** para Wii U GamePad WUP-010 con wup-homebrew 2.10.1. No es una aplicación para instalar en la consola Wii U ni un sitio web. No necesita Internet para funcionar.

- Izquierda: temporizador independiente de 00:01 a 99:59. Ajuste de minutos y segundos, inicio, pausa, reinicio y aviso sonoro.
- Derecha: metrónomo de 30–300 BPM, compás de 1–8 tiempos, sonido igual en todos los tiempos, indicador visual, Tap Tempo, inicio/parada y silencio. El deslizador de volumen del GamePad sigue funcionando.
- Debajo del temporizador: cronómetro independiente con décimas, pausa y reinicio. Las tres herramientas pueden correr a la vez. El botón TOP 10 abre un ranking persistente de los diez tiempos más largos, ordenados de mayor a menor, con fecha y hora local de la pausa o finalización. Reanudar una sesión actualiza el mismo registro. Si el GamePad aún no sincronizó su hora, se muestra fecha no disponible. La temporización utiliza el reloj monotónico; no depende del número de fotogramas dibujados.

## Instalar en el GamePad

1. Instala/actualiza el [Homebrew Menu](https://github.com/ravensclawx/wup-homebrew) a la versión 2.10.1. El proyecto genera una app, no modifica firmware.
2. En GitHub, entra en **Actions**, abre la última ejecución correcta de **Build Wii U GamePad app** y descarga el artefacto `rhythm-pad-wup`. Descomprímelo.
3. En el propio GamePad abre el menú homebrew. Con File Sharing (FTP) copia `rhythm_pad.wup` a `/apps/` (o utiliza Netloader con el botón Y y `wuplink.py` del SDK).
4. Abre Rhythm Pad desde el menú.

## Controles
- Pantalla táctil: todos los botones.
- Izquierda: alternar temporizador y cronómetro; derecha: seleccionar metrónomo; A: iniciar o pausar; B: salir.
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

## Instalar desde Homebrew App Store

1. Abre App Store en el Homebrew Menu (boton +).
2. Pulsa Y, abre Repositories y añade la URL HTTPS:
   https://jose123412345.github.io/rhythm-pad-wup/
3. Actualiza el catalogo y selecciona Rhythm Pad; instala la app desde la tienda.

GitHub Actions genera el catalogo con el mkrepo.py oficial de wup-homebrew: repo.json, zips/rhythm_pad.zip y packages/rhythm_pad/icon.png. La publicacion solo se completa despues de compilar y validar el paquete.