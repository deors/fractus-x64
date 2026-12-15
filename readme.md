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
| Rueda del ratón | Acercar o alejar el plano en Mandelbrot, Julia y biomorfos |
| Arrastre con el botón derecho | Desplazar el plano |
| `G` | Grabar el dibujo actual |
| `F` | Activar o detener la rotación de la paleta |
| `+` y `-` | Ajustar la velocidad de rotación |
| Retroceso | Invertir el sentido de rotación |
| `I` | Mostrar u ocultar información en pantalla |
| `M` | Mostrar u ocultar los metadatos cuando estén disponibles |
| `H` | Mostrar u ocultar la ayuda al pie del dibujo |
| Esc | Cancelar una selección en curso o volver al menú desde el dibujo |

### Parámetros de animación de Julia

En **Parámetros por defecto de conjuntos fractales**, pulsa **Siguiente** dos veces. En la página 3/3, selecciona una trayectoria para mostrar sus parámetros y habilitar **Guardar**. Pulsa **Esc** para elegir otra trayectoria. Puedes preparar una trayectoria lineal (inicio y final), circular (centro y radio) o elíptica (centro y dos radios). El círculo y la elipse comparten el centro. Puedes ajustar la duración de 1 a 600 segundos, el sentido y la repetición. La opción de ida y vuelta se aplica a la trayectoria lineal.

**Guardar** conserva los cambios de las tres páginas en `fractus.cfg`. **Anterior** mantiene el borrador y **Cancelar** lo descarta. Estos ajustes son comunes a los dos métodos de Julia. En **Conjuntos de Gaston Julia**, elige **Tiempo de escape** o **Estimación de distancias** y pulsa **Animar**. El encuadre, las iteraciones y el color se toman del formulario. La trayectoria guardada determina la constante compleja de cada fotograma. **Dibujar** sigue usando la constante del formulario.

Cada ciclo calcula 30 fotogramas por segundo configurado (450 para 15 segundos). Se muestran en orden, sin almacenar la secuencia completa. Si el cálculo supera el tiempo disponible por fotograma, el ciclo tarda más. Sin repetición, queda visible el último fotograma. Pulsa **Espacio** para pausar o reanudar, **G** para guardar un fotograma y **Esc** para salir.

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

Las pruebas cubren biomorfos, fractales, formatos, fuentes y el uso de la paleta incrustada al cargar un dibujo.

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
