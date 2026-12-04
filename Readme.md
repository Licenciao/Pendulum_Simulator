# Pendulum Simulator

Colección de simuladores interactivos escritos en C y Python para observar cómo se mueven distintos tipos de péndulos, por qué dos brazos unidos se vuelven impredecibles y cómo comprobar en vivo si los cálculos de la computadora siguen respetando las leyes de la física.

## Contenido

- [Qué hace este proyecto](#qué-hace-este-proyecto)
- [Aplicación principal: Péndulo Doble Lab](#aplicación-principal-péndulo-doble-lab)
- [Qué muestran los medidores y gráficas en tiempo real](#qué-muestran-los-medidores-y-gráficas-en-tiempo-real)
- [Pruebas físicas en vivo y verificación automática](#pruebas-físicas-en-vivo-y-verificación-automática)
- [Cómo se ve en acción](#cómo-se-ve-en-acción)
- [Cómo funciona la física y el cálculo](#cómo-funciona-la-física-y-el-cálculo)
- [Otros simuladores y material de apoyo](#otros-simuladores-y-material-de-apoyo)
- [Cómo instalar y ejecutar](#cómo-instalar-y-ejecutar)

---

## Qué hace este proyecto

Un péndulo de un solo brazo es fácil de predecir: va y viene al mismo ritmo una y otra vez. Pero basta con colgar un segundo brazo del primero para que el movimiento cambie por completo. Una diferencia diminuta al soltarlo, casi imposible de notar a simple vista, hace que al cabo de unos segundos tome un camino totalmente distinto.

Este repositorio reúne varios programas para explorar ese comportamiento. Su pieza central es **Péndulo Doble Lab**, una aplicación de escritorio que no solo dibuja el movimiento, sino que vigila en todo momento qué tan confiables son sus propios cálculos y permite poner a prueba la física directamente desde la pantalla.

---

## Aplicación principal: Péndulo Doble Lab

Ubicada en `Main-Program/pendulo_lab/`, funciona en Windows y en Linux. La ventana está dividida en cuatro zonas: la animación del péndulo arriba a la izquierda, los controles abajo a la izquierda, los medidores y gráficas arriba a la derecha, y el panel de pruebas físicas abajo a la derecha.

### Animación y péndulo gemelo

En el recuadro principal se ve el punto fijo blanco, los dos brazos, la masa superior (azul), la masa inferior (roja) y la estela azul del recorrido.

Junto al péndulo principal aparece de forma opcional un **péndulo gemelo amarillo** semitransparente. Ese gemelo arranca en exactamente la misma posición, pero calcula el movimiento dando pasos de tiempo el doble de pequeños. Mientras ambos se mueven juntos, la simulación es fiel; en cuanto empiezan a separarse, puedes ver con tus propios ojos el momento en que los pequeños errores de cálculo y el caos toman el control.

### Controles y ajustes

- **Reproducción:** botones para pausar o continuar, avanzar un solo paso (`+1 Paso`), reiniciar, cambiar la velocidad (`1x`, `2x`, `5x`, `10x`) y encender o apagar el gemelo de referencia (`Gemelo Ref`).
- **Atajos de teclado:** `Espacio` para pausar o reanudar, `R` para reiniciar y `Esc` para cerrar la ventana.
- **Formas de calcular el movimiento:** puedes cambiar entre tres métodos en cualquier momento:
  - **Euler (`Euler O1`):** avanza en línea recta usando la velocidad y aceleración del instante actual. Es el más sencillo, pero acumula error muy rápido; sirve para ver cómo falla un cálculo poco preciso.
  - **Runge-Kutta de 4 pasos (`RK4 O4`):** prueba cuatro pendientes dentro de cada instante y las promedia. Es mucho más preciso en tramos cortos y medianos.
  - **Gauss-Legendre de 4to orden (`GL-IRK4 Simp`):** ajusta cada paso de manera equilibrada para conservar casi intacta la energía durante mucho tiempo y permitir recorrer el movimiento hacia atrás sin perder exactitud cuando no hay fricción.
- **Tamaño del paso de tiempo (`dt`):** seleccionable entre `0.01 s`, `0.005 s`, `0.002 s` y `0.001 s`. Si el segundo brazo se hace muy corto respecto al primero, el programa divide automáticamente cada paso en subpasos internos para evitar que las cuentas se desestabilicen.
- **Configuraciones rápidas:**
  - `Preset Caótico (b=0)`: sin fricción, masas de `1 kg`, brazos de `1 m`, ángulos iniciales de `120°` y `-10°`.
  - `Preset Disipativo (b=0.5)`: con fricción en ambas uniones, ángulos iniciales de `90°` y `-30°`, pensado para observar cómo pierde energía hasta quedar quieto.
  - `Preset Pequeños (<5 deg)`: sin fricción, arranca en `3°` y `0°`, donde el péndulo se mueve de forma ordenada y predecible.
- **Parámetros editables en pantalla:**
  - Masas: `m1` (`0.1` a `10 kg`) y `m2` (`0` a `10 kg`; incluso con `m2 = 0` el cálculo sigue funcionando sin errores).
  - Largos de brazo: `l1` (`0.2` a `5 m`) y `l2` (`0.01` a `5 m`, o `0 m` cuando la segunda unión está bloqueada).
  - Fricción en las uniones: `b1` y `b2` (`0` a `5`).
  - Ángulos iniciales: `th1_0` y `th2_0` (`-180°` a `180°`).
  - Gravedad: `g` (`0.5` a `30 m/s²`, valor inicial `9.81`).
  - Casilla **Bloquear 2a articulación:** fija la segunda unión para que los dos brazos actúen como una sola varilla rígida con dos masas.
- **Protección automática:** si alguna cuenta llegara a producir un valor inválido o infinito, el simulador se pausa solo y muestra un aviso en pantalla para que puedas reiniciar sin que el programa se cierre de golpe.

---

## Qué muestran los medidores y gráficas en tiempo real

En la barra superior del péndulo aparece el reloj de la simulación, el método elegido, el paso de tiempo y un semáforo de estado: `CONFIABLE` (verde), `DEGRADACION DETECTABLE` (amarillo), `NO PREDICTIVO / BASURA ALTA` (rojo) o `CONVERGIDO AL EQUILIBRIO` (azul, cuando hay fricción y el péndulo ya se detuvo abajo).

El panel superior derecho desglosa esos datos en vivo:

- **Desviación o balance de energía:**
  - Sin fricción, mide qué tanto se aleja la energía total actual respecto a la energía con la que empezó. El límite estricto está fijado en `0.000001%` (una millonésima por ciento).
  - Con fricción, suma la energía que le queda al péndulo más la energía que se convirtió en calor por el roce y comprueba que siga igualando la energía inicial.
- **Diferencia de trayectoria frente al gemelo:** indica cuántos grados separan al péndulo principal del gemelo de paso fino, y marca el segundo exacto en que esa brecha supera `1°`.
- **Nivel de caos (exponente de Lyapunov):** corre una tercera copia invisible del péndulo desplazada una milmillonésima de radián al inicio y mide qué tan rápido se aleja. Cuando el valor supera `0.05` por segundo marca el movimiento como `CAOTICO` y calcula cuántos segundos aproximados durará la predicción antes de divergir; de lo contrario lo marca como `REGULAR`.
- **Desglose de energía:** muestra en Joules la energía total (`E`), la de movimiento (`T`), la de altura (`V`) y la perdida por fricción (`Q_dis`).
- **Tiempo de frenado (solo con fricción):** mide cuántos segundos tarda el péndulo en asentarse abajo. Para no confundirse con un paso fugaz por el centro, exige que ambos ángulos se mantengan a menos de `0.5°` de la vertical y con menos del `0.01%` de energía restante durante un segundo completo seguido.
- **Dos vistas de gráfica intercambiables:**
  1. **Trayectorias:** dibuja hasta cuatro curvas al mismo tiempo (`Azul m1`, `Rojo m2`, `Gemelo 1` y `Gemelo 2`) frente al tiempo transcurrido. Cada línea tiene su propia casilla para encenderla o apagarla, botones rápidos para activar `Todas (4/4)` o `Ninguna (0/4)`, y un botón para alternar el eje vertical entre ángulos envueltos de `-180°` a `+180°` o ángulos continuos sin saltos.
  2. **Basura log10:** grafica el error de energía (verde) y la diferencia de trayectoria (azul) en escala de potencias de 10, junto a una línea roja horizontal que marca el límite de `0.000001%`.

---

## Pruebas físicas en vivo y verificación automática

El panel inferior derecho ofrece tres pestañas para comprobar que el simulador respeta leyes conocidas de la física (todas corren sin fricción):

1. **Conservación de energía (`1. Conservacion E(t)`):** suelta el péndulo desde `120°` y `-10°` y grafica la energía total en amarillo frente a la energía de movimiento en azul, sobre una línea verde horizontal que marca la energía inicial. Abajo muestra el error frente al límite rojo de `0.000001%`. Trae botones directos para comparar tu configuración actual contra **Euler** (que falla al instante), **RK4** (`dt = 0.001 s`) y **Gauss-Legendre** (`dt = 0.002 s`).
2. **Casos límite (`2. Casos Limite`):** comprueba que el modelo del péndulo doble reproduce casos más simples cuya respuesta exacta se conoce:
   - `2a: <5 deg + FFT`: suelta el péndulo en `3°` y `0°`, analiza los ritmos de oscilación presentes en el movimiento y dibuja su espectro de frecuencias comparado con dos líneas verdes que marcan las dos frecuencias exactas teóricas.
   - `2b: m2 -> 0`: pone la masa inferior en cero exacto y cronometra los cruces por el centro para comprobar que el brazo superior oscila con el mismo período que un péndulo simple.
   - `2c: Bloqueo L2=0` y `2c-alt: L2=0.01`: compara el período medido cuando la segunda unión queda bloqueada (o cuando el segundo brazo es cien veces más corto que el primero) contra el de un solo péndulo rígido equivalente.
3. **Reversibilidad temporal (`3. Reversibilidad`):** sin fricción, las leyes de la mecánica funcionan igual hacia adelante que hacia atrás. Esta prueba deja correr el péndulo un tiempo elegido (`1` a `15 s`, por defecto `5 s`) dibujando una estela azul, luego invierte de golpe las dos velocidades y corre exactamente los mismos pasos de regreso dibujando una estela verde encima. Al terminar se pausa sola y reporta qué tan cerca volvió del ángulo y velocidad de partida.

Además de las pruebas en pantalla, `Main-Program/pendulo_lab/tests/test_suite.c` incluye una **batería automática de 19 verificaciones** en terminal que revisa todas las pruebas anteriores, los cálculos de caos y frenado con fricción, el reposo exacto con energía cero, el inicio horizontal a `90°`, los historiales de las cuatro trayectorias y el rechazo seguro de valores inválidos.

---

## Cómo se ve en acción

### 1. Inicio confiable con Gauss-Legendre

A los `3.31 s`, el método Gauss-Legendre conserva la energía con una desviación casi nula (`1.590e-09%`). En la gráfica superior derecha las curvas del péndulo principal y de su gemelo se superponen, y en la inferior el error permanece muy por debajo de la línea roja.

![Simulación estable con Gauss-Legendre a los 3.31 segundos](docs/capturas/01_gauss_legendre_confiable.png)

### 2. Seguimiento limpio de las cuatro trayectorias

A los `3.74 s`, el estado sigue en `CONFIABLE` y las cuatro curvas activas (`Azul m1`, `Rojo m2`, `Gemelo 1` y `Gemelo 2`) permiten comparar ángulo por ángulo el comportamiento de ambos brazos frente a su referencia.

![Comparación de las cuatro trayectorias de ángulo en el tramo confiable](docs/capturas/04_trayectorias_cuatro_curvas.png)

### 3. Cuando el caos separa al gemelo aunque la energía siga intacta

A los `26.04 s` con el mismo método, la conservación de energía sigue vigente (`2.703e-11%`), pero el caos propio del péndulo doble amplificó las mínimas diferencias hasta separar el péndulo principal del gemelo amarillo a partir de los `18.63 s`. Esto muestra la diferencia entre conservar bien la energía y poder predecir una trayectoria caótica a largo plazo.

![Divergencia por caos a los 26.04 segundos con energía aún conservada](docs/capturas/02_caos_divergencia_26s.png)

### 4. Contraste rápido con el método de Euler

Con Euler al mismo paso (`0.002 s`), en solo `2.76 s` la energía ya se desvió más de `4.3%`, la alarma energética saltó prácticamente desde el primer instante (`0.002 s`), el gemelo se despegó a los `0.55 s` y la curva verde de error sube de golpe muy por encima de la línea roja.

![Falla rápida del método de Euler en conservación de energía y trayectoria](docs/capturas/03_euler_falla_energia.png)

---

## Cómo funciona la física y el cálculo

En todos los simuladores planos los ángulos se miden desde la vertical hacia abajo (cero grados significa que el brazo cuelga recto). A partir del ángulo y el largo de cada brazo, el programa ubica primero la masa superior desde el punto fijo y luego suma el desplazamiento del segundo brazo para dibujar la masa inferior.

Si quieres consultar el desarrollo matemático completo con todas las derivaciones paso a paso, está reunido en `docs/Guia_Matematica_Pendulo_Lab.pdf`. Aquí se explica la esencia de lo que calcula el software en palabras claras.

### 1. Cómo se mueve el péndulo doble

En cada instante el programa calcula qué tan rápido se acelera cada brazo combinando tres efectos que actúan al mismo tiempo:

- **El peso de las masas:** la gravedad jala ambos brazos hacia abajo y busca devolverlos al punto más bajo.
- **El tirón mutuo entre brazos:** cuando el brazo inferior gira rápido, jala y sacude al brazo superior; a su vez, el movimiento del brazo superior arrastra la base del inferior. Ese ida y vuelta constante es lo que hace que el movimiento sea tan sensible y difícil de predecir.
- **La fricción en las uniones:** si `b1` o `b2` son mayores que cero, cada articulación aplica un freno proporcional a qué tan rápido está girando ese brazo.

En **Péndulo Doble Lab**, las cuentas internas están despejadas de forma especial para no dividir nunca entre la masa inferior (`m2`). Gracias a eso puedes bajar `m2` hasta cero exacto y observar cómo el brazo superior se comporta como un péndulo simple sin que el programa genere errores.

Cuando activas la casilla **Bloquear 2a articulación**, ambos brazos quedan alineados formando una sola barra rígida con las dos masas pegadas a ella: el programa suma el peso y la resistencia al giro de ambas masas y las mueve como un único péndulo compuesto.

### 2. Energía y balance con fricción

El simulador vigila en cada paso la relación más importante de la mecánica:

$$E_{\text{total}} = E_{\text{movimiento}} + E_{\text{altura}}$$

- **Energía de movimiento:** depende de las masas, los largos, qué tan rápido gira cada brazo y cómo se acompañan o se oponen sus giros en ese instante.
- **Energía de altura:** vale cero cuando ambos brazos cuelgan completamente abajo y crece a medida que suben. Internamente se calcula con una identidad equivalente al seno del ángulo medio para no perder precisión cuando el péndulo apenas se inclina.
- **Pérdida por fricción:** cuando hay roce, cada unión convierte parte del movimiento en calor a un ritmo proporcional al cuadrado de su velocidad de giro.

Sin fricción, la energía total debería mantenerse clavada en la energía inicial. Con fricción, la energía que queda en el péndulo más el calor acumulado por el roce debe seguir igualando a la energía inicial. El porcentaje de error que muestra el panel mide justamente qué tanto se desvía esa cuenta respecto al valor de partida (y si el péndulo arranca quieto abajo con energía cero, usa una escala física fija de referencia para evitar divisiones entre cero).

### 3. Cómo avanzan los tres métodos en el tiempo

Una computadora no puede calcular el tiempo de forma continua; lo corta en rebanadas muy pequeñas (`dt`) y actualiza posiciones y velocidades paso a paso siguiendo esta idea base:

$$\text{Estado siguiente} = \text{Estado actual} + (\text{ritmo de cambio} \times \text{paso de tiempo})$$

La diferencia entre los tres métodos está en qué tan bien estiman ese ritmo de cambio dentro de cada rebanada:

- **Euler:** mira solo la velocidad y aceleración al inicio del paso y da el salto recto hacia adelante. Es muy rápido de calcular, pero el error crece casi de inmediato y termina inyectando energía falsa al péndulo.
- **Runge-Kutta de 4 pasos (RK4):** prueba el movimiento en cuatro puntos dentro del mismo paso (al inicio, dos veces a la mitad y una al final) y calcula un promedio ponderado dando más peso a los puntos del centro. Así logra una trayectoria mucho más fiel.
- **Gauss-Legendre de 2 etapas:** en lugar de avanzar a ciegas hacia adelante, busca dos puntos intermedios que sean coherentes consigo mismos mediante un pequeño ajuste repetitivo hasta que las cifras casi no cambian (si hace falta, parte el paso a la mitad). Cuando no hay fricción y ambos brazos están libres, trabaja directamente con los ángulos y los momentos de giro; eso le permite conservar la energía prácticamente intacta durante mucho tiempo y recorrer el movimiento hacia atrás casi sin error.

Además, si el segundo brazo es muy corto respecto al primero y la unión está libre, el péndulo inferior oscila mucho más rápido que el superior; en ese caso el programa detecta automáticamente esa rigidez y divide cada paso en varios subpasos internos (hasta 200) para mantener la estabilidad.

### 4. Cómo trabajan el medidor de caos y las pruebas físicas

- **Ritmo de caos y horizonte de predicción:** el simulador corre en silencio una copia sombra que arranca separada una milmillonésima de radián del péndulo principal. Cada veinteavo de segundo mide cuánto se estiró esa distancia, registra su crecimiento promedio y vuelve a acercar la copia a la distancia inicial en la misma dirección. Si ese ritmo promedio es positivo y sostenido, el sistema es caótico y con ese mismo número estima cuántos segundos pasarán antes de que una diferencia mínima se vuelva mayor a `1°`.
- **Frecuencias en ángulos pequeños (`2a`):** cuando el péndulo se suelta a menos de `5°`, el caos desaparece y el movimiento se comporta como la mezcla de dos ritmos limpios de vaivén (uno lento con ambos brazos yendo juntos y otro rápido con los brazos en direcciones opuestas). El programa analiza los ángulos grabados para descubrir qué frecuencias aparecen realmente en la simulación y las compara contra las dos frecuencias exactas que predice la teoría para esas masas y largos.
- **Período en casos límite (`2b` y `2c`):** para un péndulo simple de ángulos pequeños, el tiempo que tarda un vaivén completo depende solo de su largo `L` y de la gravedad `g`:

$$T = 2\pi\sqrt{\frac{L}{g}}$$

  El programa cronometra cada cruce ascendente por el centro y compara ese tiempo contra la fórmula ideal y también contra el período exacto ajustado a la amplitud inicial (calculado con promedios sucesivos entre la media aritmética y la geométrica). Cuando la segunda articulación está bloqueada, reemplaza `L` por el largo equivalente de la barra rígida con las dos masas.
- **Reversibilidad temporal (`V3`):** al invertir el signo de ambas velocidades tras un tramo sin fricción y correr la misma cantidad exacta de pasos, la trayectoria de vuelta debería calcar la de ida. Al terminar, el programa mide la distancia total entre los ángulos finales y los iniciales, y comprueba que las velocidades hayan quedado exactamente opuestas a las de partida.

### 5. Qué modelan los demás simuladores del repositorio

- **Cadena de N brazos rígidos (`pendulo_n_c.c`):** extiende la misma lógica del péndulo doble a una cadena de hasta 300 varillas rígidas conectadas una tras otra. En cada paso suma el peso que cuelga debajo de cada articulación, resuelve todas las aceleraciones acopladas de golpe y avanza con Runge-Kutta de 4 pasos.
- **Péndulo doble elástico de seda de araña (`pendulo_doble_elastico_c.c`):** sustituye las barras rígidas por hilos elásticos con las propiedades de la seda de araña (muy resistente y algo flexible) y sigue directamente la posición horizontal y vertical de cada masa usando fuerza igual a masa por aceleración. Cada hilo solo jala cuando se estira más allá de su largo natural (si se acorta, se afloja como una cuerda), frena ligeramente sus vibraciones internas y tiene una tensión máxima de ruptura que depende de la resistencia del material y su grosor:

$$T_{\max} = \sigma_{\max} \cdot A$$

  Si la tensión de cualquiera de los dos hilos supera ese límite, el hilo se rompe, la simulación se detiene y avisa qué masa cayó.
- **Péndulo doble en tres dimensiones (`pendulo_3d.c`):** mueve las dos masas libremente en el espacio (izquierda-derecha, arriba-abajo y profundidad) con gravedad y una resistencia suave del aire. Actualiza las posiciones usando las dos posiciones anteriores y aplica en cada paso veinte pequeños reajustes rápidos para mantener intacto el largo rígido de las dos varillas.
- **Péndulo simple en Python (`pendulo_main.py`):** representa un péndulo de un solo brazo con oscilación suave cuya amplitud se apaga poco a poco por fricción, mostrando en vivo la tensión del brazo y la fuerza que lo empuja a lo largo del arco.

---

## Otros simuladores y material de apoyo

| Ruta | Qué contiene |
| :--- | :--- |
| `Main-Program/pendulo_lab/` | Aplicación principal interactiva en C con interfaz gráfica, medidores en vivo, pruebas físicas y scripts para Windows y Linux. |
| `Main-Program/pendulo_doble_c.c` y `pendulo_doble2_c.c` | Versiones anteriores e independientes del péndulo doble en C con RK4. |
| `Main-Program/pendulo_doble.py` | Péndulo doble en Python animado con Matplotlib (sin dependencias extra fuera de NumPy y Matplotlib). |
| `Main-Program/pendulo_n_c.c` | Simulador en C de una cadena de hasta 300 brazos rígidos conectados. |
| `Main-Program/pendulo_doble_elastico_c.c` | Péndulo doble en C con hilos elásticos de seda de araña que se rompen al superar su tensión máxima. |
| `Main-Program/pendulo_3d.c` | Péndulo doble en tres dimensiones escrito en C con la biblioteca gráfica Raylib. |
| `Main-Program/pendulo_main.py` y `pendulo.ipynb` | Simulador de péndulo simple en Python y cuaderno interactivo. |
| `docs/` | Tres guías en PDF (`Manual_Analisis_Pendulum_Simulator.pdf`, `Guia_Matematica_Pendulo_Lab.pdf` y `Analisis_Main_C_Pendulo_Lab.pdf`) con el desarrollo detallado del proyecto y del código. |

---

## Cómo instalar y ejecutar

### Péndulo Doble Lab en Windows

El repositorio ya incluye el ejecutable listo para abrir sin instalar librerías adicionales:

```powershell
cd Main-Program\pendulo_lab
.\pendulo_lab.exe
```

Si prefieres compilarlo desde cero con MSYS2 (entorno UCRT64):

```powershell
cd Main-Program\pendulo_lab
make all
.\test_suite.exe
.\pendulo_lab.exe
```

### Péndulo Doble Lab en Linux o WSL

La subcarpeta `Main-Program/pendulo_lab/linux/` incluye dos ayudantes que instalan lo necesario, compilan el programa y corren las pruebas por ti.

Instalación (una sola vez):

```bash
cd Main-Program/pendulo_lab
bash linux/instalar_linux.sh
```

Para abrir la aplicación:

```bash
./linux/ejecutar_linux.sh
```

Opciones útiles adicionales:

```bash
./linux/ejecutar_linux.sh --test       # Corre las 19 pruebas fisicas en la terminal
./linux/ejecutar_linux.sh --smoke      # Comprueba el arranque sin abrir ventana
./linux/ejecutar_linux.sh --software   # Usa dibujo por software (util en maquinas virtuales)
```

Más detalles de resolución de problemas en Linux están disponibles en `Main-Program/pendulo_lab/linux/LEEME_LINUX.md`.

### Simuladores en Python

Requieren Python con `numpy` y `matplotlib`:

```bash
python Main-Program/pendulo_doble.py
python Main-Program/pendulo_main.py
```
