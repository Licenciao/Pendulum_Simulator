#!/usr/bin/env bash
# ==============================================================================
# ejecutar_linux.sh — Lanzador en Linux para Pendulo Doble Lab
# ==============================================================================
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BIN_DIR="${SCRIPT_DIR}/bin"
APP_BIN="${BIN_DIR}/pendulo_lab"
TEST_BIN="${BIN_DIR}/test_suite"

MODE="gui"
FORCE_SOFTWARE=0
VIDEO_DRIVER=""

if [[ -t 1 ]]; then
    C_WARN='\033[1;33m'
    C_ERR='\033[0;31m'
    C_INFO='\033[0;36m'
    C_RST='\033[0m'
else
    C_WARN=''; C_ERR=''; C_INFO=''; C_RST=''
fi

info() { printf "${C_INFO}[INFO]${C_RST} %s\n" "$*"; }
warn() { printf "${C_WARN}[WARN]${C_RST} %s\n" "$*"; }
err()  { printf "${C_ERR}[ERR ]${C_RST} %s\n" "$*" >&2; }

show_help() {
    cat <<EOF
Uso: bash ejecutar_linux.sh [OPCIONES]

Lanza la interfaz grafica de Pendulo Doble Lab compilada en Linux,
o ejecuta sus pruebas de verificacion.

Opciones:
  (sin opciones)  Abre la interfaz grafica SDL2 + Nuklear
  --test          Ejecuta las 15 pruebas cientificas headless (test_suite)
  --smoke         Ejecuta la prueba de humo GUI en modo headless (30 frames)
  --software      Fuerza renderizado por software (util en VMs / drivers Mesa)
  --x11           Fuerza SDL_VIDEODRIVER=x11
  --wayland       Fuerza SDL_VIDEODRIVER=wayland
  -h, --help      Muestra esta ayuda
EOF
}

for arg in "$@"; do
    case "$arg" in
        --test)     MODE="test" ;;
        --smoke)    MODE="smoke" ;;
        --software) FORCE_SOFTWARE=1 ;;
        --x11)      VIDEO_DRIVER="x11" ;;
        --wayland)  VIDEO_DRIVER="wayland" ;;
        -h|--help)  show_help; exit 0 ;;
        *)
            err "Opcion no reconocida: ${arg}"
            show_help
            exit 1
            ;;
    esac
done

# Verificar existencia de binarios compilados
if [[ "${MODE}" == "test" ]]; then
    if [[ ! -x "${TEST_BIN}" ]]; then
        err "No se encontro el ejecutable ${TEST_BIN}."
        err "Ejecuta primero: bash \"${SCRIPT_DIR}/instalar_linux.sh\""
        exit 1
    fi
    exec "${TEST_BIN}"
fi

if [[ ! -x "${APP_BIN}" ]]; then
    err "No se encontro el ejecutable ${APP_BIN}."
    err "Ejecuta primero: bash \"${SCRIPT_DIR}/instalar_linux.sh\""
    exit 1
fi

if [[ "${MODE}" == "smoke" ]]; then
    info "Ejecutando prueba de humo headless..."
    exec env SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software "${APP_BIN}" --smoke-test
fi

# Verificar entorno grafico antes de lanzar GUI
if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then
    err "No se detecto una sesion grafica activa (DISPLAY y WAYLAND_DISPLAY estan vacios)."
    warn "Si estas conectado por SSH sin entorno grafico o en una terminal TTY:"
    warn "  - Usa 'bash ${SCRIPT_DIR}/ejecutar_linux.sh --test' para correr las pruebas cientificas."
    warn "  - Usa 'bash ${SCRIPT_DIR}/ejecutar_linux.sh --smoke' para la prueba de humo headless."
    warn "  - O conectate con X11 forwarding (ssh -X) / WSLg activo."
    exit 1
fi

ENV_ARGS=()
if [[ "${FORCE_SOFTWARE}" -eq 1 ]]; then
    info "Forzando renderizado SDL por software (SDL_RENDER_DRIVER=software)."
    ENV_ARGS+=(SDL_RENDER_DRIVER=software)
fi
if [[ -n "${VIDEO_DRIVER}" ]]; then
    info "Forzando backend de video SDL: ${VIDEO_DRIVER}"
    ENV_ARGS+=("SDL_VIDEODRIVER=${VIDEO_DRIVER}")
fi

if [[ "${#ENV_ARGS[@]}" -gt 0 ]]; then
    exec env "${ENV_ARGS[@]}" "${APP_BIN}"
else
    exec "${APP_BIN}"
fi
