#!/usr/bin/env bash
# ==============================================================================
# instalar_linux.sh — Instalador y compilador nativo en Linux para Pendulo Lab
#
# Bibliotecas y elementos verificados/instalados:
#   - Compilador C11 (gcc o clang) + libc/libm
#   - pkg-config (o pkgconf)
#   - SDL2 de desarrollo >= 2.0.18 (SDL_GetTicks64 + SDL_RenderGeometryRaw)
#   - Headers embebidos Nuklear (third_party/nuklear.h y nuklear_sdl_renderer.h)
#
# Compila en linux/build/ y deposita binarios ELF en linux/bin/ sin alterar
# ningun archivo ni ejecutable de Windows (.exe).
# ==============================================================================
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
BIN_DIR="${SCRIPT_DIR}/bin"

MIN_SDL_VER="2.0.18"
DO_CHECK_ONLY=0
DO_NO_INSTALL=0
DO_CLEAN=0

# --- Colores seguros (solo si stdout es TTY) ---
if [[ -t 1 ]]; then
    C_OK='\033[0;32m'
    C_WARN='\033[1;33m'
    C_ERR='\033[0;31m'
    C_INFO='\033[0;36m'
    C_RST='\033[0m'
else
    C_OK=''; C_WARN=''; C_ERR=''; C_INFO=''; C_RST=''
fi

info() { printf "${C_INFO}[INFO]${C_RST} %s\n" "$*"; }
ok()   { printf "${C_OK}[ OK ]${C_RST} %s\n" "$*"; }
warn() { printf "${C_WARN}[WARN]${C_RST} %s\n" "$*"; }
err()  { printf "${C_ERR}[ERR ]${C_RST} %s\n" "$*" >&2; }

show_help() {
    cat <<EOF
Uso: bash instalar_linux.sh [OPCIONES]

Instala dependencias del sistema (si faltan), valida SDL2 >= ${MIN_SDL_VER},
compila Pendulo Doble Lab en Linux (ELF nativo) y ejecuta la verificacion
automatica (test_suite + smoke-test).

Opciones:
  --check-only   Solo verifica dependencias, headers y version de SDL2 (no instala ni compila)
  --no-install   No invoca el gestor de paquetes (asume dependencias ya instaladas)
  --clean        Elimina linux/build y linux/bin antes de compilar
  -h, --help     Muestra esta ayuda

Ejemplos:
  bash linux/instalar_linux.sh
  bash linux/instalar_linux.sh --check-only
  bash linux/instalar_linux.sh --no-install --clean
EOF
}

for arg in "$@"; do
    case "$arg" in
        --check-only) DO_CHECK_ONLY=1 ;;
        --no-install) DO_NO_INSTALL=1 ;;
        --clean)      DO_CLEAN=1 ;;
        -h|--help)    show_help; exit 0 ;;
        *)
            err "Opcion no reconocida: ${arg}"
            show_help
            exit 1
            ;;
    esac
done

# --- 1. Verificar sistema operativo ---
OS_NAME="$(uname -s 2>/dev/null || echo unknown)"
if [[ "${OS_NAME}" != "Linux" ]]; then
    warn "Este instalador esta disenado para Linux/WSL (sistema detectado: ${OS_NAME})."
    if [[ "${DO_CHECK_ONLY}" -eq 0 ]]; then
        err "Abortando compilacion fuera de Linux. Usa --check-only si solo deseas inspeccionar archivos."
        exit 1
    fi
fi

# --- 2. Verificar integridad de archivos del proyecto ---
info "Verificando estructura del proyecto en: ${PROJECT_DIR}"
REQUIRED_FILES=(
    "include/physics.h"
    "include/integrators.h"
    "include/telemetry.h"
    "include/validators.h"
    "include/ui_sdl.h"
    "src/physics.c"
    "src/integrators.c"
    "src/telemetry.c"
    "src/validators.c"
    "src/nk_impl.c"
    "src/ui_sdl.c"
    "src/main.c"
    "tests/test_suite.c"
    "third_party/nuklear.h"
    "third_party/nuklear_sdl_renderer.h"
)

MISSING_SRC=0
for rel in "${REQUIRED_FILES[@]}"; do
    if [[ ! -s "${PROJECT_DIR}/${rel}" ]]; then
        err "Archivo faltante o vacio: ${PROJECT_DIR}/${rel}"
        MISSING_SRC=1
    fi
done
if [[ "${MISSING_SRC}" -ne 0 ]]; then
    err "El proyecto esta incompleto. Copia la carpeta pendulo_lab/ completa."
    exit 1
fi
ok "Todos los archivos fuente y headers de Nuklear estan presentes."

# --- 3. Utilidades de deteccion e instalacion multi-distro ---
run_priv() {
    if [[ "${EUID:-$(id -u)}" -eq 0 ]]; then
        "$@"
    elif command -v sudo >/dev/null 2>&1; then
        sudo "$@"
    else
        err "Se requieren permisos de administrador (sudo/root) para ejecutar: $*"
        return 2
    fi
}

detect_compiler() {
    if command -v gcc >/dev/null 2>&1; then
        echo "gcc"
    elif command -v clang >/dev/null 2>&1; then
        echo "clang"
    else
        echo ""
    fi
}

has_sdl2_dev() {
    if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2 2>/dev/null; then
        return 0
    fi
    if command -v sdl2-config >/dev/null 2>&1; then
        return 0
    fi
    return 1
}

get_sdl2_version() {
    if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2 2>/dev/null; then
        pkg-config --modversion sdl2
    elif command -v sdl2-config >/dev/null 2>&1; then
        sdl2-config --version
    else
        echo "0.0.0"
    fi
}

version_ge() {
    # Retorna 0 si $1 >= $2 (versionado semantico)
    local v1="$1" v2="$2"
    [[ "$(printf '%s\n%s\n' "${v2}" "${v1}" | sort -V | head -n 1)" == "${v2}" ]]
}

install_dependencies() {
    info "Detectando gestor de paquetes para instalar dependencias faltantes..."
    if command -v apt-get >/dev/null 2>&1; then
        info "Distro basada en Debian/Ubuntu detectada (apt-get)."
        run_priv apt-get update
        run_priv apt-get install -y build-essential pkg-config libsdl2-dev
    elif command -v dnf >/dev/null 2>&1; then
        info "Distro basada en Fedora/RHEL detectada (dnf)."
        run_priv dnf install -y gcc make pkgconf-pkg-config SDL2-devel
    elif command -v pacman >/dev/null 2>&1; then
        info "Distro basada en Arch Linux detectada (pacman)."
        run_priv pacman -Sy --needed --noconfirm base-devel pkgconf sdl2
    elif command -v zypper >/dev/null 2>&1; then
        info "Distro basada en openSUSE detectada (zypper)."
        run_priv zypper --non-interactive install gcc make pkg-config libSDL2-devel
    elif command -v apk >/dev/null 2>&1; then
        info "Distro Alpine Linux detectada (apk)."
        run_priv apk add --no-cache build-base pkgconf sdl2-dev
    else
        err "Gestor de paquetes no soportado automaticamente."
        err "Instala manualmente: compilador C11 (gcc/clang), pkg-config y SDL2-dev (>= ${MIN_SDL_VER})."
        return 1
    fi
}

CC_BIN="$(detect_compiler)"
NEED_INSTALL=0
if [[ -z "${CC_BIN}" ]]; then
    warn "No se encontro compilador C (gcc/clang)."
    NEED_INSTALL=1
else
    ok "Compilador C detectado: ${CC_BIN} ($("${CC_BIN}" --version | head -n 1))"
fi

if ! command -v pkg-config >/dev/null 2>&1 && ! command -v sdl2-config >/dev/null 2>&1; then
    warn "No se encontro pkg-config ni sdl2-config."
    NEED_INSTALL=1
fi

if ! has_sdl2_dev; then
    warn "No se encontraron headers/librerias de desarrollo de SDL2."
    NEED_INSTALL=1
fi

if [[ "${NEED_INSTALL}" -eq 1 ]]; then
    if [[ "${DO_CHECK_ONLY}" -eq 1 ]]; then
        err "Faltan dependencias del sistema. Ejecuta sin --check-only para instalarlas."
        exit 1
    elif [[ "${DO_NO_INSTALL}" -eq 1 ]]; then
        err "Faltan dependencias y se especifico --no-install."
        exit 1
    else
        install_dependencies
        CC_BIN="$(detect_compiler)"
    fi
fi

# --- 4. Validar compilador y version minima de SDL2 ---
if [[ -z "${CC_BIN}" ]]; then
    err "Sigue sin encontrarse gcc/clang tras la instalacion."
    exit 1
fi

if ! has_sdl2_dev; then
    err "No se detecto SDL2 de desarrollo tras la instalacion."
    exit 1
fi

SDL_VER="$(get_sdl2_version)"
if ! version_ge "${SDL_VER}" "${MIN_SDL_VER}"; then
    err "Version de SDL2 insuficiente: detectada ${SDL_VER}, requerida >= ${MIN_SDL_VER}."
    err "Motivo: Nuklear SDL_Renderer y main.c requieren SDL_RenderGeometryRaw y SDL_GetTicks64."
    err "En Ubuntu 20.04 o distros antiguas, actualiza SDL2 (>= 2.0.18) o usa Ubuntu 22.04+/Debian 12+."
    exit 1
fi
ok "SDL2 de desarrollo detectada: v${SDL_VER} (>= ${MIN_SDL_VER})."

if [[ "${DO_CHECK_ONLY}" -eq 1 ]]; then
    ok "Verificacion completada con exito (--check-only)."
    exit 0
fi

# --- 5. Obtener flags de SDL2 en arrays seguros ---
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2 2>/dev/null; then
    read -r -a SDL_CFLAGS_ARR <<< "$(pkg-config --cflags sdl2)"
    read -r -a SDL_LIBS_ARR   <<< "$(pkg-config --libs sdl2)"
else
    read -r -a SDL_CFLAGS_ARR <<< "$(sdl2-config --cflags)"
    read -r -a SDL_LIBS_ARR   <<< "$(sdl2-config --libs)"
fi

# --- 6. Compilacion nativa aislada en linux/build y linux/bin ---
if [[ "${DO_CLEAN}" -eq 1 ]]; then
    info "Limpiando compilacion previa de Linux..."
    rm -rf "${BUILD_DIR}" "${BIN_DIR}"
fi
mkdir -p "${BUILD_DIR}" "${BIN_DIR}"

CFLAGS=(
    -std=c11 -O2 -Wall -Wextra -Werror
    "-I${PROJECT_DIR}/include"
    "-I${PROJECT_DIR}/third_party"
)
NKFLAGS=(
    -std=c11 -O2
    "-I${PROJECT_DIR}/include"
    "-I${PROJECT_DIR}/third_party"
    -Wno-unused-parameter
    -Wno-sign-compare
    -Wno-missing-field-initializers
    -Wno-unused-but-set-variable
)

info "Compilando nucleo fisico y validadores (C11 estricto)..."
for mod in physics integrators telemetry validators; do
    "${CC_BIN}" "${CFLAGS[@]}" -c "${PROJECT_DIR}/src/${mod}.c" -o "${BUILD_DIR}/${mod}.o"
done

info "Compilando Nuklear + interfaz SDL2..."
"${CC_BIN}" "${NKFLAGS[@]}" "${SDL_CFLAGS_ARR[@]}" -c "${PROJECT_DIR}/src/nk_impl.c" -o "${BUILD_DIR}/nk_impl.o"
"${CC_BIN}" "${CFLAGS[@]}"  "${SDL_CFLAGS_ARR[@]}" -c "${PROJECT_DIR}/src/ui_sdl.c"  -o "${BUILD_DIR}/ui_sdl.o"
"${CC_BIN}" "${CFLAGS[@]}"  "${SDL_CFLAGS_ARR[@]}" -c "${PROJECT_DIR}/src/main.c"    -o "${BUILD_DIR}/main.o"

info "Enlazando ejecutables nativos ELF en ${BIN_DIR}..."
"${CC_BIN}" \
    "${BUILD_DIR}/physics.o" \
    "${BUILD_DIR}/integrators.o" \
    "${BUILD_DIR}/telemetry.o" \
    "${BUILD_DIR}/validators.o" \
    "${BUILD_DIR}/nk_impl.o" \
    "${BUILD_DIR}/ui_sdl.o" \
    "${BUILD_DIR}/main.o" \
    "${SDL_LIBS_ARR[@]}" -lm \
    -o "${BIN_DIR}/pendulo_lab"

"${CC_BIN}" "${CFLAGS[@]}" \
    "${BUILD_DIR}/physics.o" \
    "${BUILD_DIR}/integrators.o" \
    "${BUILD_DIR}/telemetry.o" \
    "${BUILD_DIR}/validators.o" \
    "${PROJECT_DIR}/tests/test_suite.c" \
    -lm \
    -o "${BIN_DIR}/test_suite"

chmod +x "${BIN_DIR}/pendulo_lab" "${BIN_DIR}/test_suite" \
         "${SCRIPT_DIR}/instalar_linux.sh" "${SCRIPT_DIR}/ejecutar_linux.sh"

ok "Compilacion nativa Linux completada sin advertencias."

# --- 7. Verificacion post-instalacion ---
info "Ejecutando bateria cientifica headless (test_suite)..."
"${BIN_DIR}/test_suite"

info "Ejecutando prueba de humo GUI headless (SDL_VIDEODRIVER=dummy)..."
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software "${BIN_DIR}/pendulo_lab" --smoke-test

ok "Instalacion y verificacion en Linux completadas con exito."
printf "\nPara iniciar el simulador ejecuta:\n  %s/ejecutar_linux.sh\n\n" "${SCRIPT_DIR}"
