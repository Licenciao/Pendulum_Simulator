# Pendulum Simulator

Colección de simuladores interactivos escritos en C y Python para observar cómo se mueven distintos tipos de péndulos, por qué dos brazos unidos se vuelven impredecibles y cómo comprobar en vivo si los cálculos de la computadora siguen respetando las leyes de la física.

## Contenido

- [Qué hace este proyecto](#qué-hace-este-proyecto)
- [Aplicación principal: Péndulo Doble Lab](#aplicación-principal-péndulo-doble-lab)
- [Qué muestran los medidores y gráficas en tiempo real](#qué-muestran-los-medidores-y-gráficas-en-tiempo-real)
- [Pruebas físicas en vivo y verificación automática](#pruebas-físicas-en-vivo-y-verificación-automática)
- [Cómo se ve en acción](#cómo-se-ve-en-acción)
- [Ecuaciones utilizadas](#ecuaciones-utilizadas)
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
  - Sin fricción, mide qué tanto se aleja la energía total actual respecto a la energía con la que empezó. El límite estricto está fijado en `0.000001%` ($10^{-6}\%$).
  - Con fricción, suma la energía que le queda al péndulo más la energía que se convirtió en calor por el roce y comprueba que siga igualando la energía inicial.
- **Diferencia de trayectoria frente al gemelo:** indica cuántos grados separan al péndulo principal del gemelo de paso fino, y marca el segundo exacto en que esa brecha supera `1°`.
- **Nivel de caos (exponente de Lyapunov):** corre una tercera copia invisible del péndulo desplazada una milmillonésima de radián al inicio ($10^{-9}$) y mide qué tan rápido se aleja. Cuando el valor supera `0.05 s^-1` marca el movimiento como `CAOTICO` y calcula cuántos segundos aproximados durará la predicción antes de divergir; de lo contrario lo marca como `REGULAR`.
- **Desglose de energía:** muestra en Joules la energía total (`E`), la de movimiento (`T`), la de altura (`V`) y la perdida por fricción (`Q_dis`).
- **Tiempo de frenado (solo con fricción):** mide cuántos segundos tarda el péndulo en asentarse abajo. Para no confundirse con un paso fugaz por el centro, exige que ambos ángulos se mantengan a menos de `0.5°` de la vertical y con menos del `0.01%` de energía restante durante un segundo completo seguido.
- **Dos vistas de gráfica intercambiables:**
  1. **Trayectorias:** dibuja hasta cuatro curvas al mismo tiempo (`Azul m1`, `Rojo m2`, `Gemelo 1` y `Gemelo 2`) frente al tiempo transcurrido. Cada línea tiene su propia casilla para encenderla o apagarla, botones rápidos para activar `Todas (4/4)` o `Ninguna (0/4)`, y un botón para alternar el eje vertical entre ángulos envueltos de `-180°` a `+180°` o ángulos continuos sin saltos.
  2. **Basura log10:** grafica el error de energía (verde) y la diferencia de trayectoria (azul) en escala de potencias de 10, junto a una línea roja horizontal que marca el límite de $10^{-6}\%$.

---

## Pruebas físicas en vivo y verificación automática

El panel inferior derecho ofrece tres pestañas para comprobar que el simulador respeta leyes conocidas de la física (todas corren sin fricción):

1. **Conservación de energía (`1. Conservacion E(t)`):** suelta el péndulo desde `120°` y `-10°` y grafica la energía total en amarillo frente a la energía de movimiento en azul, sobre una línea verde horizontal que marca la energía inicial. Abajo muestra el error frente al límite rojo de $10^{-6}\%$. Trae botones directos para comparar tu configuración actual contra **Euler** (que falla al instante), **RK4** (`dt = 0.001 s`) y **Gauss-Legendre** (`dt = 0.002 s`).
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

## Ecuaciones utilizadas

En todos los modelos planos los ángulos $\theta_1$ y $\theta_2$ se miden desde la vertical hacia abajo (cero significa colgando recto), $\dot{\theta}_1, \dot{\theta}_2$ son sus velocidades de giro y $\ddot{\theta}_1, \ddot{\theta}_2$ son sus aceleraciones.

### 1. Posición de las masas en el plano

Para dibujar el péndulo a partir de los ángulos de cada brazo (con largos $l_1, l_2$):

$$x_1 = l_1 \sin\theta_1, \qquad y_1 = -l_1 \cos\theta_1$$

$$x_2 = x_1 + l_2 \sin\theta_2, \qquad y_2 = y_1 - l_2 \cos\theta_2$$

### 2. Movimiento del péndulo doble

Con $\Delta = \theta_1 - \theta_2$ (la diferencia de ángulo entre ambos brazos), gravedad $g$, masas $m_1, m_2$ y fricción en las uniones $b_1, b_2$:

**Forma acoplada clásica** (usada en `pendulo_doble_c.c` y `pendulo_doble.py`), donde los tirones de un brazo afectan directamente al otro:

$$(m_1 + m_2) l_1^2 \ddot{\theta}_1 + m_2 l_1 l_2 \cos\Delta\,\ddot{\theta}_2 = -m_2 l_1 l_2 \sin\Delta\,\dot{\theta}_2^2 - (m_1 + m_2) g l_1 \sin\theta_1 - b_1 \dot{\theta}_1$$

$$m_2 l_1 l_2 \cos\Delta\,\ddot{\theta}_1 + m_2 l_2^2 \ddot{\theta}_2 = m_2 l_1 l_2 \sin\Delta\,\dot{\theta}_1^2 - m_2 g l_2 \sin\theta_2 - b_2 \dot{\theta}_2$$

**Forma despejada sin división entre $m_2$** (usada en `pendulo_lab`), que permite bajar la masa inferior hasta $m_2 = 0$ sin que aparezcan divisiones por cero. Llamando $D = m_1 + m_2 \sin^2\Delta$ (siempre positivo mientras $m_1 > 0$):

$$\ddot{\theta}_1 = \frac{-m_2 l_2 \dot{\theta}_2^2 \sin\Delta - m_2 l_1 \dot{\theta}_1^2 \sin\Delta \cos\Delta - (m_1 + m_2) g \sin\theta_1 + m_2 g \sin\theta_2 \cos\Delta - \frac{b_1 \dot{\theta}_1}{l_1} + \frac{b_2 \dot{\theta}_2 \cos\Delta}{l_2}}{l_1 D}$$

$$\ddot{\theta}_2 = \frac{l_1 \dot{\theta}_1^2 \sin\Delta - g \sin\theta_2 - l_1 \ddot{\theta}_1 \cos\Delta}{l_2} - \frac{b_2 \dot{\theta}_2}{m_2 l_2^2}$$

Cuando $m_2 = 0$, la fricción de la segunda masa no actúa y el último término se omite.

**Cuando se bloquea la segunda articulación** ($\theta_2 = \theta_1$ y $\dot{\theta}_2 = \dot{\theta}_1$), los dos brazos se mueven como una sola barra rígida de largo total $l_{12} = l_1 + l_2$:

$$\ddot{\theta}_1 = \ddot{\theta}_2 = \frac{-g\left(m_1 l_1 + m_2 l_{12}\right)\sin\theta_1 - (b_1 + b_2)\dot{\theta}_1}{m_1 l_1^2 + m_2 l_{12}^2}$$

### 3. Energía y pérdida por fricción

La energía de movimiento ($T$) reúne el giro de ambos brazos y el empuje mutuo entre ellos:

$$T = \frac{1}{2}(m_1 + m_2) l_1^2 \dot{\theta}_1^2 + \frac{1}{2} m_2 l_2^2 \dot{\theta}_2^2 + m_2 l_1 l_2 \dot{\theta}_1 \dot{\theta}_2 \cos(\theta_1 - \theta_2)$$

La energía de altura ($V$) se mide desde el punto más bajo posible, donde vale cero. Se escribe con $\sin^2(\theta/2)$ en lugar de $1 - \cos\theta$ porque matemáticamente vale lo mismo pero evita pérdidas de precisión en la computadora cuando los ángulos son muy pequeños:

$$V = 2(m_1 + m_2) g l_1 \sin^2\!\left(\frac{\theta_1}{2}\right) + 2 m_2 g l_2 \sin^2\!\left(\frac{\theta_2}{2}\right)$$

La energía mecánica total es $E = T + V$. Si hay fricción, la energía que se pierde por segundo y su acumulado son:

$$P_{\text{dis}} = b_1 \dot{\theta}_1^2 + b_2 \dot{\theta}_2^2, \qquad Q_{\text{dis}}(t) = \int_0^t P_{\text{dis}}\,d\tau$$

El porcentaje de desviación que vigila el simulador es:

$$\text{Error}(\%) = \frac{|E_{\text{control}}(t) - E_0|}{E_{\text{ref}}} \times 100$$

donde $E_{\text{control}} = E(t)$ si no hay fricción, o $E_{\text{control}} = E(t) + Q_{\text{dis}}(t)$ si hay fricción. Como referencia $E_{\text{ref}}$ se toma la energía inicial $E_0$, salvo si el péndulo parte completamente inmóvil abajo ($E_0 = 0$), caso en que se usa la escala $(m_1 + m_2) g l_1 + m_2 g l_2$ para no dividir entre cero.

### 4. Forma con momentos (para Gauss-Legendre sin fricción)

Cuando no hay fricción, ambas masas están presentes y la segunda unión está libre, el método Gauss-Legendre trabaja con los ángulos $(\theta_1, \theta_2)$ y los momentos de giro $(p_1, p_2)$ para conservar la energía a largo plazo:

$$p_1 = (m_1 + m_2) l_1^2 \dot{\theta}_1 + m_2 l_1 l_2 \dot{\theta}_2 \cos\Delta, \qquad p_2 = m_2 l_1 l_2 \dot{\theta}_1 \cos\Delta + m_2 l_2^2 \dot{\theta}_2$$

A partir de $p_1$ y $p_2$ se recuperan las velocidades (con $D = m_1 + m_2 \sin^2\Delta$):

$$\dot{\theta}_1 = \frac{l_2 p_1 - l_1 p_2 \cos\Delta}{l_1^2 l_2 D}, \qquad \dot{\theta}_2 = \frac{-m_2 l_2 p_1 \cos\Delta + (m_1 + m_2) l_1 p_2}{m_2 l_1 l_2^2 D}$$

Y el ritmo al que cambian esos momentos en cada instante (llamando $C = m_2 l_1 l_2 \dot{\theta}_1 \dot{\theta}_2 \sin\Delta$) es:

$$\dot{p}_1 = -C - (m_1 + m_2) g l_1 \sin\theta_1 - b_1 \dot{\theta}_1, \qquad \dot{p}_2 = C - m_2 g l_2 \sin\theta_2 - b_2 \dot{\theta}_2$$

### 5. Los tres métodos para avanzar paso a paso

Si llamamos $y_n$ al estado completo del péndulo en un instante y $f(y)$ a las reglas que dicen qué tan rápido cambia ese estado:

- **Euler:**

$$y_{n+1} = y_n + \Delta t \, f(y_n)$$

- **Runge-Kutta de 4 pasos (RK4):**

$$k_1 = f(y_n), \quad k_2 = f\!\left(y_n + \frac{\Delta t}{2} k_1\right), \quad k_3 = f\!\left(y_n + \frac{\Delta t}{2} k_2\right), \quad k_4 = f(y_n + \Delta t\,k_3)$$

$$y_{n+1} = y_n + \frac{\Delta t}{6}(k_1 + 2k_2 + 2k_3 + k_4)$$

- **Gauss-Legendre de 2 etapas (orden 4):** calcula dos estados intermedios $Y_1$ y $Y_2$ que dependen de sí mismos, afinando $k_1$ y $k_2$ en un pequeño bucle hasta que casi no cambien (y dividiendo el paso a la mitad si hace falta):

$$Y_1 = y_n + \Delta t(a_{11} k_1 + a_{12} k_2), \qquad Y_2 = y_n + \Delta t(a_{21} k_1 + a_{22} k_2)$$

$$k_1 = f(Y_1), \qquad k_2 = f(Y_2), \qquad y_{n+1} = y_n + \frac{\Delta t}{2}(k_1 + k_2)$$

con los pesos fijos $a_{11} = a_{22} = \frac{1}{4}$, $a_{12} = \frac{1}{4} - \frac{\sqrt{3}}{6}$ y $a_{21} = \frac{1}{4} + \frac{\sqrt{3}}{6}$.

Además, cuando la segunda unión está libre y algún brazo es muy corto, si el paso elegido supera $0.05\sqrt{l_{\min}/g}$, el programa divide automáticamente ese paso en varios subpasos más pequeños (hasta 200) para mantener la estabilidad.

### 6. Fórmulas de los medidores y las pruebas físicas

- **Ritmo de caos (exponente de Lyapunov) y horizonte estimado:** cada $0.05\text{ s}$ se mide la distancia $d_k$ entre el péndulo y su copia sombra (que empezó separada por $\delta_0 = 10^{-9}$) y luego se vuelve a acercar a $\delta_0$ en la misma dirección:

$$\lambda_{\max} = \frac{1}{t} \sum_k \ln\!\left(\frac{d_k}{\delta_0}\right), \qquad t_{\text{Lyap}} = \frac{1}{\lambda_{\max}} \ln\!\left(\frac{\tau}{\varepsilon_0}\right)$$

donde $\tau$ equivale a `1°` en radianes y $\varepsilon_0$ es la pequeña diferencia inicial medida contra el gemelo.

- **Frecuencias naturales en ángulos pequeños (prueba `2a`):** cuando el péndulo apenas se separa de la vertical, su movimiento combina dos ritmos exactos:

$$f_{\pm} = \frac{1}{2\pi}\sqrt{\frac{g\left[(m_1 + m_2)(l_1 + l_2) \pm \sqrt{(m_1 + m_2)^2(l_1 + l_2)^2 - 4 m_1 (m_1 + m_2) l_1 l_2}\right]}{2 m_1 l_1 l_2}}$$

- **Período de oscilación en casos límite (pruebas `2b` y `2c`):** el tiempo ideal de un vaivén completo y su versión exacta para cualquier ángulo inicial $\theta_0$ son:

$$T_{\text{ideal}} = 2\pi\sqrt{\frac{L}{g}}, \qquad T(\theta_0) = \frac{2\pi\sqrt{L/g}}{\text{AGM}\!\left(1, \cos\frac{\theta_0}{2}\right)}$$

Aquí $\text{AGM}(a, b)$ toma repetidamente el promedio normal $\frac{a+b}{2}$ y el promedio multiplicativo $\sqrt{ab}$ hasta que ambos coinciden. Cuando la segunda articulación está bloqueada, el largo efectivo que sustituye a $L$ es:

$$L_{\text{ef}} = \frac{m_1 l_1^2 + m_2 (l_1 + l_2)^2}{m_1 l_1 + m_2 (l_1 + l_2)}$$

- **Error de retorno en el viaje de ida y vuelta (prueba `V3`):** al terminar el regreso, las velocidades deberían quedar con el signo contrario al inicio y los ángulos deberían volver al valor original:

$$\|\Delta\theta\|_2 = \sqrt{(\theta_1^{\text{fin}} - \theta_1^{\text{ini}})^2 + (\theta_2^{\text{fin}} - \theta_2^{\text{ini}})^2}, \qquad \|\Delta\omega\|_2 = \sqrt{(\dot{\theta}_1^{\text{fin}} + \dot{\theta}_1^{\text{ini}})^2 + (\dot{\theta}_2^{\text{fin}} + \dot{\theta}_2^{\text{ini}})^2}$$

### 7. Ecuaciones de los demás simuladores del repositorio

- **Cadena de $N$ brazos rígidos (`pendulo_n_c.c`, hasta 300 brazos):** definiendo $S_i = \sum_{k=i}^{N} m_k$ como la masa total que cuelga del brazo $i$ hacia abajo, en cada paso de RK4 se resuelve el sistema $M\,\ddot{\theta} = \text{RHS}$:

$$M_{ij} = S_{\max(i,j)}\, l_i l_j \cos(\theta_i - \theta_j)$$

$$\text{RHS}_i = -\sum_{j=1}^{N} S_{\max(i,j)}\, l_i l_j \sin(\theta_i - \theta_j)\,\dot{\theta}_j^2 - S_i g l_i \sin\theta_i - b_i \dot{\theta}_i$$

- **Péndulo doble con hilos elásticos de seda de araña (`pendulo_doble_elastico_c.c`):** cambia las varillas rígidas por hilos que se estiran (con elasticidad $E = 10\text{ GPa}$, resistencia máxima $\sigma_{\max} = 1.1\text{ GPa}$ y área transversal $A$) y sigue las posiciones $(x_1, y_1)$ y $(x_2, y_2)$ aplicando fuerza igual a masa por aceleración. Cada hilo tiene rigidez $k_i$, límite de ruptura $T_{\max}$ y solo tira cuando se estira más allá de su largo natural $l_i$:

$$k_i = \frac{E\,A}{l_i}, \qquad T_{\max} = \sigma_{\max} A, \qquad T_i = \max\!\left(0,\; k_i(L_i - l_i) + c_i \dot{L}_i\right)$$

Si la tensión $T_i$ supera $T_{\max}$, el hilo se rompe, la simulación se detiene y avisa qué masa cayó.

- **Péndulo doble en tres dimensiones (`pendulo_3d.c`):** actualiza las posiciones en el espacio $(x, y, z)$ con una resistencia suave del aire $d$ usando pasos de posición (Verlet):

$$\mathbf{r}_{n+1} = 2\mathbf{r}_n - \mathbf{r}_{n-1} + (\mathbf{g} - d\,\mathbf{v}_n)\Delta t^2$$

y luego aplica 20 correcciones rápidas en cada paso (algoritmo SHAKE) para mantener firmes los largos $|\mathbf{r}_1| = L_1$ y $|\mathbf{r}_2 - \mathbf{r}_1| = L_2$.

- **Péndulo simple en Python (`pendulo_main.py`):** modela una oscilación suave con frenado exponencial y muestra en tiempo real la tensión del brazo y la fuerza a lo largo del arco:

$$\theta(t) = A e^{-b t} \cos(\omega t), \qquad \omega = \sqrt{\frac{g}{l}}, \qquad T = m g \cos\theta + \frac{m v^2}{l}, \qquad F_t = -m g \sin\theta$$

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
