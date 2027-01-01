# Guía de diseño de diálogos de Fractus-x64

## Ventana y medidas

La interfaz usa un lienzo de **640 × 480 píxeles lógicos**. Dibuja el menú principal enmarcado como fondo, sin selección activa. Centra la ventana y calcula todas las posiciones interiores respecto a la esquina superior izquierda de la ventana. Para una ventana de ancho `W` y alto `H`, usa `x0 = (640 - W) / 2` e `y0 = (480 - H) / 2` con división entera.

Usa los anchos de referencia de cada familia y ajusta la altura al contenido. En tres columnas, si sobra ancho en el selector, reduce la columna y la ventana en la misma medida. Vuelve a centrar la ventana y desplaza también las zonas de interacción.

| Familia | Ancho |
|---|---:|
| Parámetros y configuración | 370 px |
| Parámetros en tres columnas | 608 px |
| Selección de opciones | 320 px |
| Selección de archivos | 300 px |
| Avisos y errores | 340 px |
| Vista amplia enmarcada | 568 px |

**Las dimensiones cuentan píxeles ocupados.** Los márgenes respecto a un marco se miden por diferencia de coordenadas entre los bordes correspondientes. Los huecos libres entre controles excluyen ambos extremos. Usa el mismo rectángulo para dibujar el control y detectar pulsaciones. Si una función recibe extremos inclusivos, el último píxel es `(x + ancho - 1, y + alto - 1)`.

## Distribución y espaciado

| Elemento | Medida |
|---|---:|
| Barra de título | Desde `y0 + 4`, alto 20 px |
| Inicio del primer panel | `y0 + 32` |
| Margen lateral de la ventana a los paneles | 5 px |
| Distancia entre bordes de paneles contiguos | 8 px |
| Margen interior para campos, etiquetas y opciones de radio | 16 px arriba, 10 px a los lados y abajo |
| Margen de los botones de menú y de selección respecto al marco | 8 px a cada lado y 9 px abajo |
| Altura de campos y botones de paso | 20 px |
| Separación entre filas numéricas | 6 px libres, 26 px entre inicios de fila |
| Inicio de la etiqueta | 5 px por debajo del inicio del campo |
| Separación del último panel al consejo | 8 px |
| Inicio de los botones de acción | 18 px desde el inicio de la última línea del consejo |
| Margen inferior de la ventana | 10 px |

En varias columnas, alinea los bordes superiores de los paneles de cada fila. Ajusta el borde inferior al contenido cuando las columnas tengan distinto número de opciones.

## Botones de menú y de selección

**Aplica estos márgenes en el menú principal y en todos los selectores de método o modelo.** Para un panel con extremos inclusivos `L, T, R, B`, el primer botón empieza en `L + 8`, el último de cada fila termina en `R − 8` y la última fila termina en `B − 9`. Son distancias al marco, independientes del margen de 10 px de las filas numéricas.

- **Fila horizontal.** Usa botones de 21 px de alto desde `T + 11` hasta `T + 31`, ambos incluidos. Reparte todo el ancho entre botones iguales con 10 px libres entre ellos. Para `n` botones, divide `R − L + 1 − 16 − 10 × (n − 1)` entre `n`. Distribuye el resto de forma simétrica, con una diferencia máxima de 1 px entre anchos. En un panel de 360 px caben dos botones de 167 px o tres de 108 px.
- **Selector vertical.** Cada botón ocupa todo el ancho entre los márgenes. Usa 21 px de alto y 24 px entre inicios de fila. Con extremos inclusivos, el botón termina en `y + 20`. En el menú principal conserva las filas contiguas con borde compartido y 20 px entre inicios.
- **Altura del panel.** Sitúa el borde inferior 9 px por debajo del último botón. Si otra columna exige más altura y el selector comparte su borde inferior, deja el espacio adicional debajo de la lista, sin zonas de clic. Conserva los márgenes laterales y el espaciado entre filas.
- **Etiquetas largas.** Si un nombre queda pegado al bisel, ensancha el selector tomando espacio del panel central. Comprueba que las etiquetas de parámetros sigan separadas de los campos.

## Campos numéricos y botones de paso

**Todos los botones `−` y `+` miden 30 × 20 px**, incluidos los de encuadre y los de filas con varias columnas. Con `FRACTUS_APP_RECT`, usa `FRACTUS_APP_RECT(x, y, x + 29, y + 19)`.

- Ordena cada fila de izquierda a derecha con la etiqueta, el campo, el botón `−` y el botón `+`. Alinea los tres controles por su borde superior.
- Deja 5 px libres entre el campo y `−` y otros 5 px entre `−` y `+`. El conjunto ocupa el ancho del campo más 70 px.
- Alinea el extremo derecho de los botones `+` por columna. En la última columna respeta los 10 px de margen interior.
- Ajusta el ancho del campo al valor más largo admitido, incluidos signo, decimales y espacio para el cursor. Mantén un ancho común en las filas equivalentes.
- Si falta espacio, redistribuye las filas o columnas. Mantén el tamaño de los botones y la legibilidad de las etiquetas.
- Solo un campo puede tener el foco. Al cambiar de control, valida el valor y termina la edición. Permite corregir las entradas inválidas antes de aplicar los cambios.

## Texto, color e interacción

- **Título de ventana.** Centrado en la barra azul, en blanco (`15u`) con `FRACTUS_FONT_ARIAL`. Usa `FRACTUS_FONT_SMALL` para el resto del diálogo.
- **Paneles y etiquetas.** Marco gris oscuro (`8u`) y texto negro (`0u`). Cuando proceda, incluye el nombre completo del autor en el título del panel y en los metadatos visibles. Los botones de selección pueden abreviarlo si el espacio es limitado.
- **Ayuda.** Centra el consejo sobre los botones de acción, en negro y con punto final. Usa gris (`7u`) para notas secundarias y valores calculados dentro de los paneles. Mantén su posición al cambiar de opción. Muestra los errores en rojo (`4u`).
- **Valores.** Indica el rango y la unidad cuando ayuden a interpretar el campo. Muestra las equivalencias junto al parámetro del que dependen. Separa los miles con puntos en los contadores de elementos.
- **Selección.** Usa botones de radio para opciones mutuamente excluyentes y explica qué se elige. Distingue la opción activa. Los controles deshabilitados aparecen en gris y los ocultos quedan fuera de las zonas de interacción.
- **Acciones.** Centra los botones de 100 × 20 px. Si hay dos, deja 20 px entre ellos, con la acción principal a la izquierda y «Cancelar» a la derecha. Reserva el fondo negro con texto blanco para cancelar, volver o salir. `Esc` vuelve al nivel anterior sin aplicar la edición.

## Selección, encuadre y navegación

- En tres columnas, agrupa la selección a la izquierda, los parámetros en el centro y el encuadre a la derecha.
- Si hay un selector de modelos, desactiva «Dibujar» hasta elegir uno. Mantén pulsado el modelo activo y atenúa los demás. Al pulsar de nuevo el activo, «Cancelar» o `Esc`, descarta la edición y vuelve al selector. Desde allí, `Esc` vuelve al menú principal. Conserva durante la sesión los ajustes confirmados de cada modelo.
- En «Encuadre inicial», ofrece mediante botones de radio mostrar la figura completa o definir límites. Muestra los campos de mínimos y máximos solo en modo manual. Usa X-Y en el plano y X-Y, X-Z o Y-Z según la proyección espacial. En la vista personalizada usa U-V y conserva el aviso gris «U y V son los ejes de la proyección 3D» en la misma posición en ambos modos.
- En los ejes interactivos del diálogo, el arrastre izquierdo modifica X e Y y el derecho modifica Z. En el dibujo, el arrastre izquierdo gira la vista espacial y el derecho desplaza el encuadre.
- Reserva la esquina inferior derecha para «Proyección 3D», debajo de «Encuadre inicial». Agrupa los ejes interactivos, los tres ángulos y, cuando proceda, la selección de plano. Al volver a «3D» tras seleccionar un plano, recupera los últimos ángulos personalizados o los iniciales si no se han editado. En modelos 2D deja el espacio libre, sin marco ni consejos de navegación.

## Comprobación visual

Antes de dar por terminado un diálogo nuevo o modificado, comprueba los rectángulos y una captura a 640 × 480 en los estados inicial, seleccionado y de edición.

- [ ] En cada fila de botones, el extremo izquierdo y el derecho distan 8 px del marco. El último botón dista 9 px del borde inferior salvo en los selectores altos descritos arriba.
- [ ] Las filas horizontales ocupan el ancho disponible y dejan 10 px libres entre botones. Los nombres más largos caben sin tocar el bisel.
- [ ] Los campos admiten los valores más largos, las etiquetas quedan alineadas y los botones de paso conservan sus 30 × 20 px.
- [ ] Las zonas de pulsación coinciden con los controles visibles. Prueba los extremos y los huecos, y actualiza las pruebas de navegación si cambian las coordenadas.
