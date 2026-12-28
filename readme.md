# Fractus-x64

Fractus-x64 es la versión para 64 bits de Fractus, una suite de generación de fractales que desarrollé en 1997 con Turbo C para MS-DOS de 16 bits. La versión original funcionaba en equipos 386 y 486 con modos VGA y SVGA de 256 colores, desde 320 × 200 hasta 1280 × 1024. El código original se conserva intacto fuera de este repositorio.

Esta versión mantiene la interfaz clásica pero se ha modernizado para soportar resoluciones mayores, paletas de 256 colores con 256 tonos en cada canal (frente a los 64 tonos en VGA), así como formatos de imagen BMP y PNG.

Esta versión está escrita en C11, usa SDL2 para la gestión de ventanas y los eventos y aprovecha OpenMP cuando está disponible para paralelizar el cálculo de los fractales más pesados.

## Compilar y ejecutar en Windows

Abre PowerShell en la raíz del proyecto. Necesitas **MSYS2** y **CMake 3.21 o posterior**. Añade CMake al `PATH` para poder usar también `ctest`.

Los scripts buscan MSYS2 en `C:\code\msys2` y `C:\msys64`. Si lo instalaste en otra carpeta, indica su ruta antes de continuar. Por ejemplo, `$env:MSYS2_ROOT = 'D:\msys64'`.

### Primera ejecución

```powershell
.\install-deps.bat
New-Item -ItemType Directory -Force .\dibujos
.\build-fractus-x64.bat
.\run-fractus-x64.bat
```

El instalador usa `pacman` para preparar GCC de MinGW-w64, libgomp, Ninja, SDL2 y pkgconf. La carpeta `dibujos` se crea localmente porque está excluida de Git.

El script de compilación genera **`build\src\fractus_x64.exe`** en configuración de `release` y copia las DLL de MinGW y SDL2 junto al ejecutable. En adelante, basta con ejecutar `.\run-fractus-x64.bat` desde la raíz. Si modificas el código, vuelve a ejecutar `.\build-fractus-x64.bat` antes de abrir la aplicación.

## Crear y explorar un dibujo

1. En el menú principal, elige **Conjunto de Benoit B. Mandelbrot** y selecciona **Tiempo de escape**.
2. Mantén los parámetros iniciales y pulsa **Dibujar**. Para explorar una zona, coloca el puntero sobre ella y gira la rueda del ratón. Arrastra con el botón derecho para desplazar el encuadre.
3. Pulsa **F** para ver cómo cambia el dibujo al rotar la paleta. Vuelve a pulsar **F** para detener la rotación.
4. Pulsa **G** para guardar el dibujo en `dibujos/`. Vuelve al menú con **Esc** y elige **Cargar un dibujo** para abrirlo de nuevo.

En el menú principal puedes cambiar la **Resolución de los dibujos** y el **Formato de los dibujos**. Los formatos disponibles son DRSG, PNG y BMP. Fractus trabaja con imágenes indexadas. Su lector PNG admite el formato indexado con bloques sin comprimir que genera la aplicación.

### Controles durante la visualización

| Control | Acción |
|---|---|
| Rueda del ratón | Acercar o alejar el punto de vista |
| Arrastre con el botón derecho | Desplazar el punto de vista; en el caso de conjuntos tridimensionales, mantiene la orientación de la proyección |
| `S` | Seleccionar un nuevo punto de vista mediante una zona rectangular definida con dos clicks adicionales de ratón: el primero marca la esquina superior-izquierda y el segundo la esquina inferior-derecha; en el caso de conjuntos tridimensionales, mantiene la orientación de la proyección |
| `G` | Grabar el dibujo actual en pantalla |
| `F` | Activar o detener la rotación de la paleta |
| `+` y `-` | Ajustar la velocidad de rotación |
| Retroceso | Invertir el sentido de rotación |
| `I` | Mostrar u ocultar información en pantalla |
| `M` | Mostrar u ocultar los metadatos cuando estén disponibles |
| `H` | Mostrar u ocultar la ayuda al pie del dibujo |
| Esc | Cancelar una selección en curso o volver al menú desde el dibujo |

### Controles adicionales en conjuntos específicos

Para rotar el plano donde se proyectan los aceleradores tridimensionales, mantén pulsado el botón izquierdo y mueve el ratón en vertical o en horizontal para definir la orientación. La rueda tiene función de zoom sobre el punto donde está el puntero del ratón.

En Lorenz, Rössler, Aizawa, Thomas, Halvorsen, Chua, Duffing 3D, Chen, Dadras y Sprott F, pulsa **A** para animar el dibujo con una estela que se desvanece siguiendo la trayectoria de los puntos. Pulsa **A** de nuevo para volver al dibujo completo conservando el punto de vista y la orientación iniciales.

En Hénon, Ikeda, Gumowski-Mira, Peter de Jong, Pickover, Tinkerbell, Svensson, Lozi, Field-Golubitsky y la sección de Poincaré de Duffing, pulsa **A** para ver una estela de puntos sobre el dibujo atenuado. La órbita comienza con un punto y cada punto se desvanece en cuatro segundos. Pulsa **A** de nuevo para recuperar el dibujo completo conservando el punto de vista inicial.

### Georg Duffing en 3D

En **Atractores 3D**, la fase de la fuerza externa determina el ángulo alrededor del eje Z, la posición determina el radio (`3 + x`) y la velocidad determina la altura. La trayectoria cruza de 360° a 0° sin saltos.

El dibujo parte del reposo y descarta 500 periodos antes de aplicar la fase inicial. Por defecto utiliza un paso de 0,025 y 10 000 iteraciones. Puedes girar la vista con el ratón y activar la estela con **A**. Los ajustes de Duffing 2D y 3D se conservan por separado.

### Georg Duffing en 2D

X representa la posición e Y la velocidad. Tras descartar 500 periodos, el dibujo empieza en la fase elegida entre 0° y 360°. Ambos extremos son equivalentes.

- **Sección de Poincaré** toma una muestra por periodo. Pulsa **P** para recorrer las fases y vuelve a pulsarla para pausar. El encuadre automático abarca el ciclo completo. **G** guarda la fase visible en los metadatos del dibujo.
- **Espacio de fases continuo** une los pasos de la trayectoria, con 64 pasos por periodo. Para distinguir unas vueltas de otras, prueba con el exponente 3 (1.000 pasos). El color indica la fase de la fuerza externa.

**A** activa y desactiva la estela en ambas vistas. Al iniciar la estela, el recorrido de fase se pausa. Al reanudarlo con **P**, la estela se desactiva.

### Grabar una animación de Julia en MP4

Durante una animación de Julia clásica o DEM, pulsa **V** para iniciar la grabación desde el primer fotograma. Se guarda un ciclo completo en `dibujos/fractusNNNN.mp4`, aunque la reproducción esté en bucle.

Junto al MP4 se guarda `dibujos/fractusNNNN.json` con los datos del primer fotograma y un bloque `animation` con la trayectoria, sus parámetros, el sentido y las opciones de reproducción. Incluye la duración del ciclo configurado, los fotogramas por segundo, el número de fotogramas grabados y la duración efectiva del vídeo.

* **V** de nuevo finaliza y guarda lo grabado hasta ese momento.
* **Espacio** pausa o reanuda sin añadir fotogramas duplicados.
* **Esc** sale de la animación y descarta la grabación sin terminar.

El vídeo conserva la resolución de dibujo y la paleta, sin controles ni textos superpuestos. FFmpeg codifica en H.264 (YUV 4:2:0) a 30 FPS, sin audio. El cálculo y la codificación pueden tardar más que la duración final del vídeo.

Para grabar se necesita FFmpeg con `libx264`. En Windows coloca `ffmpeg.exe` junto a `fractus_x64.exe` o en el PATH. CMake también lo busca en `build/ffmpeg-portable/bin` al configurar y lo copia junto al ejecutable al compilar. En Linux debe estar disponible como `ffmpeg` en el PATH.

### Parámetros por defecto de conjuntos fractales

Este diálogo define los valores iniciales que encontrarás en las ventanas de dibujo y animación. Al arrancar, Fractus lee `fractus.cfg`. Si el archivo aún no existe, como suele ocurrir en la primera ejecución, usa los valores de fábrica. Puedes empezar a dibujar sin configurar nada.

Usa **Anterior** y **Siguiente** para recorrer las cinco páginas sin perder los cambios.

| Página | Ventanas | Valores iniciales |
|---|---|---|
| 1/5 | Mandelbrot y Julia | Ambos conjuntos comparten el máximo de iteraciones y el radio de escape al cuadrado, tanto para tiempo de escape como para estimación de distancias. |
| 1/5 | Biomorfos de Pickover | Máximo de iteraciones, radio de escape al cuadrado y umbral de corte propios. |
| 2/5 | Plasmas | Cada método tiene su propia semilla. También puedes ajustar la dispersión del plasma de punto medio, el grano del de Brent Mulvey y el número de círculos y el radio máximo del senoidal. |
| 3/5 a 5/5 | Animación de Julia | Cada trayectoria tiene su propia página y sus propios ajustes de recorrido y reproducción. La 3/5 corresponde a Lineal, la 4/5 a Circular y la 5/5 a Elíptica. |

**Guardar** aplica los cambios de las cinco páginas de inmediato y los escribe en `fractus.cfg` para los próximos arranques. **Cancelar** descarta los cambios pendientes de todas las páginas.

Puedes experimentar en las ventanas de dibujo sin cambiar los valores guardados. Por ejemplo, si modificas las iteraciones al dibujar un conjunto de Julia, la próxima vez que inicies Fractus volverás a tener el valor compartido con Mandelbrot. Cada vez que abras **Animar**, podrás elegir una trayectoria y ajustar sus valores para esa ejecución. Fractus no guarda la trayectoria elegida.

**Restaurar parámetros de los conjuntos** recupera los valores de fábrica de las cinco páginas y los guarda en `fractus.cfg`. La resolución, el formato de imagen y las paletas se mantienen.

### Paletas, configuración y recursos

**Cargar un dibujo** muestra la imagen con su propia paleta. Al volver al menú se recupera la paleta activa. Si quieres utilizar los colores de esa imagen en los siguientes dibujos, elige **Cargar la paleta de un dibujo**.

También puedes abrir paletas `.drsp` de `paletas/`, modificar o copiar colores, crear gradientes y guardar el resultado desde el menú principal. Fractus conserva la configuración en `fractus.cfg`.

Si copias la aplicación a otra carpeta, lleva el ejecutable, sus DLL, el archivo de fuentes `fractus.fon` y la carpeta `paletas/`. Asegúrate de que `dibujos/` existe y tiene permisos de escritura.

## Compilar en Linux o desde MSYS2

Desde la raíz del proyecto, con GCC, Ninja y CMake en el `PATH`, ejecuta `sh ./build-fractus-x64.sh`. En Linux inicia la aplicación con `./build/src/fractus_x64`. En una terminal MSYS2 de Windows usa `./build/src/fractus_x64.exe`.

El script de shell reconoce `MSYS2_ROOT` en formato de ruta de la terminal. Si CMake no encuentra SDL2, intenta descargarlo y compilarlo. El script `.bat` de Windows comprueba primero que SDL2 esté instalado localmente.

## Desarrollo y pruebas

### Probar la aplicación completa

Después de compilar con el script de Windows, ejecuta las pruebas desde PowerShell. Ajusta la primera línea si MSYS2 está instalado en otra ruta.

```powershell
$mingw = 'C:\code\msys2\mingw64'
$env:Path = "$mingw\bin;$env:Path"
$env:CMAKE_PREFIX_PATH = $mingw
ctest --test-dir build --output-on-failure
```

Las pruebas cubren biomorfos, fractales, formatos, fuentes, animaciones y el uso de la paleta incrustada al cargar un dibujo.

La prueba [test_attractors_config](tests/test_attractors_config.c) comprueba los menús y parámetros de los atractores 2D y 3D, el encuadre, el zoom, el desplazamiento, la rotación 3D y las estelas. Para ejecutarla por separado, usa `ctest --test-dir build -R '^test_attractors_config$' --output-on-failure`.

### Depurar con CMake

Con el entorno anterior preparado, puedes utilizar los [presets de CMake](CMakePresets.json). Para compilar con símbolos de depuración y ejecutar esa versión en Windows, usa estos comandos.

```powershell
cmake --preset debug
cmake --build --preset debug
ctest --test-dir build/debug --output-on-failure
.\build\debug\src\fractus_x64.exe
```

El preset `release` sigue los mismos pasos sustituyendo `debug` por `release`. Cada preset usa su propia carpeta. **`run-fractus-x64.bat` siempre abre la copia de `build\src`**, incluso si acabas de compilar con un preset.

### Probar solo el motor matemático

Si trabajas en las fórmulas, la precisión o el cálculo paralelo, puedes compilar el motor sin instalar SDL2. Esta opción permite aislar los cálculos de la interfaz y del acceso a archivos. Necesitas un compilador C11, CMake y Ninja.

```sh
cmake -S . -B build/core-only -G Ninja -DFRACTUS_CORE_ONLY=ON
cmake --build build/core-only
ctest --test-dir build/core-only --output-on-failure
```

Se generan las bibliotecas `fractus_base` y `fractus_core` y las pruebas de biomorfos y fractales. Para obtener el ejecutable gráfico, los conversores y las demás pruebas, usa la compilación completa. CMake guarda las opciones por directorio, de ahí la carpeta separada `build/core-only`.

### Organización del código

El [CMakeLists.txt de la raíz](CMakeLists.txt) define las opciones del proyecto. [src/CMakeLists.txt](src/CMakeLists.txt) coordina los módulos y cada uno declara sus fuentes y dependencias en su propio `CMakeLists.txt`.

| Carpeta | Responsabilidad |
|---|---|
| [src/app](src/app/) | Arranque, navegación, vistas, zoom, renderizado y edición de paletas |
| [src/core](src/core/) | Algoritmos fractales, precisión numérica y geometría del plano |
| [src/base](src/base/) | Tipos comunes, paletas y conversión de píxeles indexados a RGBA |
| [src/ui](src/ui/) | Tipografías, campos numéricos y controles de la interfaz |
| [src/platform](src/platform/) | Ventanas, eventos SDL2, recursos y presentación |
| [src/io](src/io/) | Configuración, rutas, formatos de imagen, paletas y metadatos |
| [src/tools](src/tools/) | Conversores `drsg2bmp`, `drsg2drsp` y `drsp2drsg` |
| [tests](tests/) | Pruebas automatizadas con CTest |
