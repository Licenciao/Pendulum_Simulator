# Péndulo Doble Lab (C11 + SDL2 + Nuklear)

Adaptación modular del simulador de péndulo doble en C (`pendulo_doble_c.c`) con telemetría en tiempo real de basura numérica, horizonte de validez / tiempo de convergencia y subapartado de validaciones físicas en vivo.

## Compilación y Ejecución

### En Windows (MSYS2 UCRT64)
Desde PowerShell:
```powershell
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;" + $env:PATH
cd "g:\escuela\MATERIA_MODELADO\pendulo\Main-Program\pendulo_lab"
make all
.\test_suite.exe
.\pendulo_lab.exe
```

### En Linux / WSL
Instalar dependencias una sola vez (`sudo apt install build-essential libsdl2-dev pkg-config`) y ejecutar:
```bash
make all
make test
make run
```

## Controles y Subapartado de Validación
- **Atajos de teclado:** `Espacio` (Play/Pausa), `R` (Reiniciar), `Esc` (Salir).
- **Panel de Telemetría (superior derecho):** muestra deriva energética ($|\Delta E / E_0|\%$ o balance disipativo $|E + Q_{\text{dis}} - E_0|/E_0\%$), basura de trayectoria frente a gemelo $\Delta t/2$ (visible en el canvas como péndulo fantasma amarillo), exponente máximo de Lyapunov $\lambda_{\max}$, **horizonte de validez** ($t_E, t_{\text{div}}, t_{\text{Lyap}}$) en régimen conservativo o **tiempo de convergencia** ($t_{\text{conv}}$) en régimen disipativo.
- **Subapartado de Validación (inferior derecho):**
  1. **Conservación de Energía ($b=0$):** gráfica $E(t)$ y $\log_{10}(|\Delta E/E_0|\%)$ con umbral rojo en $10^{-6}\%$ y comparador rápido Euler vs RK4 vs Gauss-Legendre IRK4 simpléctico.
  2. **Casos Límite:** `2a` ángulos pequeños ($<5^\circ$) con FFT Radix-2 en vivo frente a frecuencias normales exactas $f_-, f_+$; `2b` masa inferior nula ($m_2 = 0$ regularizado) frente a $T = 2\pi\sqrt{l_1/g}$; `2c` bloqueo rígido de la 2ª articulación ($L_2 \to 0$) y alternativa de brazo corto libre con *sub-stepping* automático.
  3. **Reversibilidad Temporal:** ejecuta $T_{\text{rev}}$ (default $5\,\text{s}$) de ida (traza azul), invierte velocidades angulares $(\dot{\theta}_1,\dot{\theta}_2)\to(-\dot{\theta}_1,-\dot{\theta}_2)$ y regresa $T_{\text{rev}}$ exactos (traza verde superpuesta), midiendo $\|\Delta\theta\|_2$ y $\|\Delta\omega\|_2$.
