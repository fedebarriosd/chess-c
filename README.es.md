# Chess

Juego de ajedrez completo para dos jugadores, escrito en C11 con [raylib](https://www.raylib.com/) sobre un motor de reglas con bitboards pequeño, rápido y totalmente testeado.

[Read in English](README.md)

![Captura de pantalla](docs/screenshot.png)

## Características

- **Reglas completas**: enroque, captura al paso, promoción (con selector), jaque, jaque mate, ahogado, material insuficiente, regla de los cincuenta movimientos y triple repetición.
- **Interfaz cuidada**: mover con clic o arrastrando, pistas de movimientos legales, resaltado del último movimiento y del jaque, movimientos animados (también el enroque), coordenadas, efectos de sonido, ventana redimensionable y tablero que se puede girar.
- **Panel de partida**: turno, estado de jaque y resultado, material capturado con el balance, y lista de jugadas con desplazamiento en notación algebraica estándar.
- **Deshacer**: podés retroceder todas las jugadas que quieras.
- **Soporte FEN**: copiá la posición actual al portapapeles o pegá una para empezar desde ella.
- **Motor rápido**: generación de movimientos legales con bitboards y ataques por rayos, validada contra resultados perft publicados (alrededor de 100 millones de nodos por segundo en una laptop reciente).
- **Separación limpia**: el motor de reglas (`src/core`) no depende de gráficos y está cubierto por tests automáticos.

## Compilación

Requisitos: un compilador C11 y [CMake](https://cmake.org/) 3.16 o superior. Si raylib 5.5+ no está instalada, CMake la descarga y compila por vos (con `-DCHESS_FETCH_RAYLIB=OFF` se desactiva).

```bash
git clone https://github.com/Fedebarriosd/chess-c.git
cd chess-c
cmake -B build
cmake --build build -j
./build/chess
```

El ejecutable busca la carpeta `assets/` junto a sí mismo, así que se puede lanzar desde cualquier directorio.

<details>
<summary>Notas por plataforma</summary>

**Linux**: si raylib se descarga en lugar de estar instalada, su compilación necesita los headers habituales de X11/OpenGL. En Debian/Ubuntu:

```bash
sudo apt install build-essential cmake libasound2-dev libx11-dev libxrandr-dev libxi-dev \
    libgl1-mesa-dev libxcursor-dev libxinerama-dev libwayland-dev libxkbcommon-dev
```

En Arch alcanza con `sudo pacman -S --needed cmake gcc raylib`.

**macOS**: `brew install cmake raylib` y compilar como arriba.

**Windows**: usá Visual Studio (con la carga de trabajo "Desarrollo para el escritorio con C++") o MSYS2/MinGW y ejecutá los mismos comandos de CMake. Con MSVC el ejecutable queda en `build\Release\`.

</details>

### Instalación

```bash
cmake --install build --prefix ~/.local
```

### Opciones de compilación

| Opción | Por defecto | Descripción |
| --- | --- | --- |
| `CHESS_BUILD_APP` | `ON` | Compila la aplicación gráfica (requiere raylib) |
| `CHESS_BUILD_TESTS` | `ON` | Compila los tests |
| `CHESS_BUILD_TOOLS` | `ON` | Compila la herramienta `chess-perft` |
| `CHESS_FETCH_RAYLIB` | `ON` | Descarga raylib si no está instalada |
| `CHESS_SANITIZE` | `OFF` | Activa AddressSanitizer y UBSan |

## Controles

| Entrada | Acción |
| --- | --- |
| Clic izquierdo / arrastrar | Seleccionar una pieza y luego hacer clic o soltarla en una casilla resaltada |
| Clic derecho, `Esc` | Cancelar la selección |
| `Q` `R` `B` `N` | Elegir la pieza de promoción (o hacer clic en ella) |
| `U`, `Backspace`, `←` | Deshacer la última jugada |
| `N` | Partida nueva (presionar dos veces si hay una partida en curso) |
| `F` | Girar el tablero |
| `Ctrl+C` / `Ctrl+V` | Copiar la posición actual como FEN / empezar desde un FEN del portapapeles |
| `F3` | Mostrar u ocultar el panel de depuración (FPS, FEN) |

También se puede pasar una posición por línea de comandos: `chess --fen "<FEN>"`.

## Tests y herramientas

```bash
ctest --test-dir build --output-on-failure
```

La suite verifica el generador de movimientos contra conteos perft conocidos (posición inicial, Kiwipete y otras cuatro posiciones estándar), además del análisis de FEN, la notación y las reglas de fin de partida.

`chess-perft` cuenta nodos para cualquier posición, útil para depurar el generador:

```bash
./build/chess-perft 6                                      # posición inicial, profundidad 6
./build/chess-perft --divide --fen "<FEN>" 4               # desglose por movimiento
```

## Estructura del proyecto

```
src/core/    Motor de reglas: bitboards, tablas de ataque, movimientos, FEN, SAN, estado de partida
src/app/     Aplicación raylib: entrada (app.c), dibujo (view.c), recursos
tests/       Tests del motor (perft, reglas)
tools/       Herramienta de línea de comandos chess-perft
assets/      Imágenes de piezas, efectos de sonido y tipografías
```

## Notas sobre las reglas

Las tablas por cincuenta movimientos y por triple repetición se aplican automáticamente (en el juego oficial las reclama un jugador, o se aplican a los 75 movimientos y a la quíntuple repetición). El juego no tiene reloj ni oponente controlado por la computadora.

## Créditos

Desarrollado por **Fede Barrios** ([@fedebarriosd](https://github.com/fedebarriosd)). Las piezas, la tipografía Inter y raylib son de terceros; los autores y licencias están en [CREDITS.md](CREDITS.md).

## Licencia

Distribuido bajo la **GNU Affero General Public License v3.0**. Ver [LICENSE](LICENSE).
