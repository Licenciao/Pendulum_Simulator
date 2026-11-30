# Péndulo Doble Lab — Instalación y Ejecución en Linux

Esta subcarpeta contiene los scripts nativos para instalar dependencias, compilar y ejecutar **Péndulo Doble Lab** en cualquier distribución moderna de Linux o WSL2 (WSLg), sin modificar ni interferir con los ejecutables de Windows (`pendulo_lab.exe`).

## Requisitos mínimos
- **Compilador C11:** `gcc` o `clang` + biblioteca matemática `libm`
- **Herramienta de metadatos:** `pkg-config` (`pkgconf`)
- **Gráficos:** **SDL2 ≥ 2.0.18** (`libsdl2-dev` / `SDL2-devel` / `sdl2`)
- **UI:** `nuklear.h` y `nuklear_sdl_renderer.h` *(ya incluidos en `../third_party/`)*
- **Sesión gráfica:** X11 (`$DISPLAY`), Wayland (`$WAYLAND_DISPLAY`) o WSLg

## Instalación (una sola vez)
Desde la carpeta `pendulo_lab/`:

```bash
bash linux/instalar_linux.sh
```

El instalador automáticamente:
1. Detecta tu distribución (`apt-get`, `dnf`, `pacman`, `zypper` o `apk`) e instala las bibliotecas faltantes.
2. Verifica que `SDL2 >= 2.0.18` esté disponible.
3. Compila los binarios ELF nativos en `linux/bin/pendulo_lab` y `linux/bin/test_suite` (objetos en `linux/build/`).
4. Otorga permisos `+x` a los scripts y binarios.
5. Corre las **15 pruebas científicas** (`test_suite`) y la prueba de humo GUI headless (`--smoke-test`).

### Opciones útiles del instalador
```bash
bash linux/instalar_linux.sh --check-only         # Solo audita dependencias sin instalar ni compilar
bash linux/instalar_linux.sh --no-install         # Compila sin invocar sudo/gestor de paquetes
bash linux/instalar_linux.sh --clean              # Recompila desde cero
```

## Ejecución
```bash
./linux/ejecutar_linux.sh
```
*(Si se perdieron los permisos `+x` al copiar desde Windows/USB, ejecuta `bash linux/ejecutar_linux.sh` o `chmod +x linux/*.sh`.)*

### Modos adicionales de ejecución
```bash
./linux/ejecutar_linux.sh --test       # Ejecuta las 15 pruebas científicas en terminal
./linux/ejecutar_linux.sh --smoke      # Prueba de humo headless (sin pantalla)
./linux/ejecutar_linux.sh --software   # Renderizado por software (máquinas virtuales / Mesa)
./linux/ejecutar_linux.sh --x11        # Fuerza backend X11
./linux/ejecutar_linux.sh --wayland    # Fuerza backend Wayland
```

## Solución rápida de problemas
- **Ubuntu 20.04 (SDL2 2.0.10):** el instalador te avisará que se requiere SDL2 ≥ 2.0.18 (por `SDL_GetTicks64` y `SDL_RenderGeometryRaw`). Recomendado Ubuntu 22.04+, Debian 12+, Fedora 36+, Arch o compilar SDL2 ≥ 2.0.18 desde fuente.
- **Sin entorno gráfico (SSH sin `-X`):** `ejecutar_linux.sh` lo detecta automáticamente y te permite validar el motor físico con `--test` o `--smoke`.
- **Pantalla negra o error de OpenGL en máquina virtual:** lanza con `./linux/ejecutar_linux.sh --software`.
