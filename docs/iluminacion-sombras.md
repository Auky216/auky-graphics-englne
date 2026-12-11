# Iluminacion, materiales y sombras — Fase 4

## Ver los resultados

La escena y los materiales estan en `crearObjetosDemo()` de `main.cpp`. La geometria
se crea una sola vez antes de generar las comparativas y medir los fotogramas.

```sh
bash run.sh --phong --pcf3
bash run.sh --flat --sin-sombras
bash run.sh --gouraud --sin-sombras
bash run.sh --sin-iluminacion
bash run.sh --alambre
bash run.sh --comparativas --sin-abrir
bash run.sh --benchmark --sin-abrir
bash run.sh --pruebas
```

El modo individual escribe `output.ppm`. Las ocho comparativas estan en
`renders/fase4/`: sin_iluminacion, flat, gouraud, phong, sombras_basicas, pcf3,
pcf5 y shadowmap (todas PPM). Flat/Gouraud/Phong de la comparativa no tienen
sombras para aislar el modelo de sombreado. Las tres siguientes usan Phong y
comparan el filtro de sombras. El CSV del benchmark se escribe en la misma carpeta.
El script solo recompila si una fuente, cabecera o el propio script es mas reciente
que el ejecutable. `--ambos` y `--2d` siguen disponibles.

Opciones adicionales combinables:

```sh
bash run.sh --phong --basico --resolucion=512
bash run.sh --phong --pcf5 --resolucion=2048
bash run.sh --phong --pcf3 --bias-minimo=0.003 --bias-pendiente=0.012
bash run.sh --normales
bash run.sh --profundidad
bash run.sh --shadowmap
bash run.sh --visibilidad
bash run.sh --difusa
bash run.sh --especular
```

`--sin-abrir` evita el visor. Los mensajes y tiempos van a stderr, conservando
stdout como PPM en las ejecuciones individuales. El mapa tiene dimensiones
independientes; la API permite mapas rectangulares y la CLI ofrece 512, 1024 y 2048.
El README mantiene la descripcion breve solicitada.

## Materiales, normales y espacio de calculo

`material.h` reutiliza `Color` y `Colores`. `Material` contiene colorBase, ambiental,
difuso, especular y brillo. Los coeficientes deben ser finitos y estar en [0,1];
el brillo debe ser finito y >=1, y los canales RGB deben estar en [0,255].
Los materiales invalidos se rechazan, no se corrigen silenciosamente. No hay
texturas ni referencias a archivos; el color base podra sustituirse por un
muestreo futuro sin alterar las ecuaciones de luz.

`Vertice` agrega una normal. `calcularNormalCara(a,b,c)` normaliza `(b-a) x (c-a)`;
una cara degenerada/no representable produce normal cero. Para normales de
vertices se suman productos cruzados SIN normalizar y se normaliza al final:
asi el peso de cada cara es proporcional a su area. Se ignoran indices invalidos
y caras degeneradas. El coste es O(vertices + triangulos).

Las esferas usan normales radiales analiticas, suaves incluso en polos y costura.
Las mallas conservan sus conteos originales: cubo de 8 vertices y piramide de 5.
Su indicador `normalesPorCara` hace que el renderer utilice el cache
`normalesCaras` en cada esquina del triangulo, manteniendo aristas duras tambien
en Gouraud y Phong, sin duplicar indices. La seleccion es una propiedad de la
geometria, independiente del modo de sombreado.

Las normales de caras y vertices se calculan al construir la malla. Despues de
editar sus posiciones/indices hay que llamar a `calcularNormalesVertices()` para
renovar ese cache (y restaurar normales analiticas si se necesitan). La deteccion
de cambios del ShadowMap es independiente y si detecta la edicion automaticamente.

Toda la iluminacion se calcula en **espacio mundo**. Una vez por objeto se obtiene:

```text
matrizNormal = transponer(inversa(bloqueLineal3x3(Model)))
N_mundo = normalizar(matrizNormal * N_local)
```

La traslacion no participa. La inversa transpuesta mantiene la perpendicularidad
con las tangentes incluso bajo escala no uniforme. Una matriz singular provoca
que la malla iluminada se omita; el modo sin iluminacion y la pasada de sombras
pueden seguir procesando su geometria. Se utiliza el control de singularidad ya
existente en `matrix.cpp`, sin inversas por fragmento.

## Luz ambiental, Lambert y Blinn-Phong

La direccion de `LuzDireccional` apunta **desde la superficie hacia la fuente**.
`prepararIluminacion()` valida colores/intensidades y normaliza L una vez por
objeto, no por pixel. La intensidad debe ser finita y no negativa. V apunta desde
la superficie hacia la camara. Ambos estan en mundo.

Con colores normalizados como vectores flotantes:

```text
ambiental = colorBase * Ka * colorAmbiental * intensidadAmbiental
lambert   = max(0, dot(N,L))
difusa    = colorBase * Kd * colorLuz * intensidadLuz * lambert
H         = normalizar(L + normalizar(V))
especular = Ks * colorLuz * intensidadLuz * pow(max(0,dot(N,H)), brillo)
final     = ambiental + visibilidad * (difusa + especular)
```

El producto de colores es componente a componente. La especular se calcula solo
si Ks>0 y Lambert>0; V nulo o H nulo dan especular cero. Las sombras no eliminan
la luz ambiental. Los colores permanecen en coma flotante hasta la conversion
final, que satura a [0,1], multiplica por 255 y redondea. Se interpretan los canales
como valores lineales de este modelo educativo: no se aplica conversion sRGB,
gamma, exposicion ni conservacion fisica de energia.

Modos del mismo pipeline:

- Sin iluminacion: color base, compatible con la API anterior que recibe `Color`.
- Flat: normal e iluminacion constantes por cara, evaluadas en su centroide.
- Gouraud: iluminacion por vertice; se reutiliza para vertices compartidos suaves.
- Phong: normal interpolada y renormalizada, evaluacion de Blinn-Phong por fragmento.

El modo alambre conserva el color base y el comportamiento anterior de aristas
con profundidad; no ilumina sus lineas ni hace una pasada solida de ocultacion.

## Atributos, clipping y profundidad

`VerticeClip` conserva posicion homogenea, posicion mundial, normal y contribuciones
ambiental/difusa/especular. Sutherland-Hodgman interpola todos esos atributos con
el mismo parametro de interseccion antes de dividir por w. No se normalizan las
normales durante el clipping: eso alteraria la interpolacion.

En pantalla se guardan `1/w` y cada atributo dividido por w. Por muestra:

```text
inversoW = suma(lambda_i / w_i)
atributo = suma(lambda_i * atributo_i / w_i) / inversoW
Z        = suma(lambda_i * Z_ndc_i)
```

Posicion mundial, normales y luz Gouraud tienen correccion perspectiva; Z NDC
sigue siendo afin en pantalla y no se vuelve a dividir. El rango de profundidad
de ambas pasadas es [0,1], y menor Z gana. El desempate RGB para Z exactamente
igual del renderer anterior se mantiene despues de calcular el color.

## Shadow mapping de dos pasadas

`ShadowMap` contiene un `BufferProfundidad<float>`, vista, proyeccion ortografica,
LightVP, configuracion de bias y PCF, estado de validez e instantaneas para cache.
`BufferProfundidad<Tipo>` en `depthbuffer.h` centraliza lectura, limites, limpieza
y comparacion, tanto para double en camara como para float en sombras. Su vector
es privado, contiguo y unidimensional. Coordenadas invalidas devuelven infinito
y las escrituras invalidas se ignoran. Se limpia a infinito para admitir Z=1.

Las pruebas acotan el error de conversion a float en [0,1] a menos de 3e-8,
frente a un bias minimo inicial de 2e-4. Esto justifica float para este mapa;
no implica precision arbitraria en escenas enormes o volumenes excesivos.

La vista de la luz se construye mirando desde el lado de L hacia el centro del
AABB mundial de los objetos relevantes. Se transforman sus ocho esquinas a esa
vista y se ajustan ancho, alto, near y far, agregando `margen`. La traslacion X/Y
de la vista centra la proyeccion ortografica existente. El ojo queda suficientemente
lejos para mantener near positivo. Se cambia el vector arriba de referencia si la
luz es casi vertical, evitando una base degenerada.

Se incluyen proyectores y receptores al ajustar el volumen, para cubrir el suelo
y los objetos. Opcionalmente `limitesFijos` usa minimo/maximo mundiales explicitos
para mantener un volumen estable. La camara nunca interviene en este ajuste.

La pasada de sombras transforma con `LightVP * Model`. Reutiliza clipping,
division, viewport de dimensiones variables y rasterizacion. Solo escribe Z;
no calcula materiales, luces ni colores. No descarta caras, de modo que los planos
delgados tambien proyectan. `ObjetoRender` controla `proyectaSombras` y
`recibeSombras` por separado.

En la pasada de camara se transforma la posicion mundial del fragmento con
LightVP. Si cae fuera de X/Y [-1,1] o Z [0,1], se considera iluminado. De lo
contrario se compara Z del receptor con la profundidad almacenada menos el bias.
La superficie curva participa en el mapa y lo consulta tambien: hay autosombreado.

## Bias y PCF

```text
bias = max(biasMinimo, biasPendiente * (1 - max(0,dot(N,L))))
iluminado = Z_receptor - bias <= Z_almacenado
```

El modulo conserva los valores iniciales `0.0002` y `0.001`. En el volumen amplio
de la demo, esos valores producen bandas de acne por cuantizacion espacial y por
los vecinos de PCF. Se verifico visualmente y se ajusto el preset de `main` a
`0.003` y `0.012` para 1024. El preset escala inversamente con la resolucion;
los argumentos manuales sustituyen ese escalamiento. Es un ajuste de esta escena,
no una constante universal.

Un bias mayor reduce acne pero puede separar la sombra del contacto o perder
sombras pequenas. El filtrado amplio exige mas margen en pendientes. Se conserva
una pequena separacion de contacto dependiente de resolucion y puede persistir
algo de autosombreado en superficies rasantes o casi coplanares: no se garantiza
eliminar simultaneamente acne y Peter Panning en cualquier geometria. No se
implementa compensacion de plano receptor, offset de normales ni PCSS.

`CalidadSombras` define un radio de kernel: Basica=0, Media=1, Alta=2. Son 1, 9 o
25 comparaciones de profundidad. Cada tap se compara individualmente y **despues**
se promedian los booleanos. Nunca se promedian primero las profundidades.

Las muestras fuera del buffer cuentan iluminadas (lectura infinito), con
denominador fijo igual al tamano del kernel. Esa politica evita sombras falsas
fuera del mapa, aunque puede aclarar sus bordes. PCF suaviza el borde en espacio
de texeles; no produce penumbra fisicamente correcta que varie con la distancia.

## Cache, memoria y trabajo de CPU

`actualizarShadowMap()` construye una instantanea numerica exacta de direccion L,
resolucion, margen, limites opcionales, flags y geometria transformada/indices de
los objetos relevantes. No usa hashes con colisiones. Cambios de luz, geometria,
transformaciones, flags o volumen regeneran el mapa. Cambios de materiales,
intensidades, PCF o bias no alteran la profundidad y no lo regeneran. Un cambio de
camara tampoco. Una entrada invalida invalida el mapa, evitando consultar datos
obsoletos. `invalidarShadowMap()` permite forzar la regeneracion.

El coste de verificar el cache es O(vertices + indices), aun cuando no haya
regeneracion. No hay un sistema complejo de versiones; se detectan incluso
ediciones hechas en la misma malla/direccion de memoria. Las dos instantaneas
reutilizan su capacidad. Cambiar el orden de los objetos puede regenerar el mapa
innecesariamente, aunque no cambia la visibilidad final.

Optimizaciones implementadas:

- Matrices combinadas y matriz normal por objeto, normales geometricas estaticas.
- Clipping en arreglos fijos (capacidad 12; un triangulo recortado por seis planos
  no supera 9 vertices), sin reservas por triangulo.
- Recorrido de aristas incremental en X con inicio por fila. Cerca de cero se
  reevalua la funcion de arista para conservar la regla superior-izquierda y las
  aristas compartidas; esa comprobacion no amplifica la cobertura con epsilon.
- Viewport y bounding boxes con dimensiones independientes, compartidos por ambas pasadas.
- Vertices y muestras temporales reutilizados entre objetos y fotogramas.
- Prueba de profundidad antes de interpolacion costosa, iluminacion y PCF.
- Sin consultas de sombras cuando no hay luz directa, salvo el depurador de visibilidad.
- Sin normalizacion de V/H ni potencia especular si el material no la usa.
- Flat/Gouraud sin reconstruir mundo/normal cuando no necesitan consultar sombras.

Las muestras visibles de una cara se agrupan antes de sombrearlas. Esto permite
medir rasterizacion y sombreado con dos intervalos por cara, sin leer el reloj por
pixel. La memoria temporal maxima es O(vertices + muestras del bounding box de
una cara), y se conserva la capacidad entre fotogramas. Una cara que cubra gran
parte de pantalla puede reservar decenas de MB. No hay hilos, SIMD manual,
jerarquias espaciales ni rasterizacion por bloques. No se afirma una mejora frente
al renderer anterior sin un benchmark equivalente de ambas versiones.

## Mediciones y pruebas

El benchmark de `main` usa `std::chrono::steady_clock`, una pasada de calentamiento,
tres pasadas forzando mapa nuevo y tres reutilizando el cache. Reporta medias en
milisegundos y contadores de fragmentos/consultas. La geometria se prepara antes.
No incluye exportacion de PPM, CSV ni mensajes de terminal.

`sombra_ms` incluye verificacion del cache, ajuste de volumen, limpieza y pasada de
profundidad. `transformacion_ms` incluye transformacion, normales, clipping y
viewport de camara. `rasterizacion_ms` incluye cobertura, prueba Z y agrupacion de
muestras. `iluminacion_ms` incluye evaluacion Flat/Gouraud/Phong, interpolacion de
atributos, PCF y conversion/escritura RGB. `total_frio_ms` incluye tambien limpieza
del fotograma y coordinacion. Las sumas pueden diferir ligeramente por costes
no clasificados y por instrumentacion. La pasada de sombras no se vuelve a contar
en los otros tiempos. El CSV con los tiempos reales se encuentra en
`renders/fase4/benchmark.csv`; las conclusiones de la medicion final estan en
`docs/benchmark-fase4.md`.

Las pruebas nuevas verifican normales conocidas, degeneradas y ponderadas,
normal radial, aristas duras, inversa transpuesta y escala no uniforme, parametros
invalidos, Lambert/Blinn-Phong y luz opuesta, sombra con ambiental, saturacion RGB,
atributos conservados por clipping y correccion perspectiva, PCF 1/9/25 con
resultados exactos, politica de borde y bias dependiente de pendiente.

Tambien prueban las tres resoluciones, precision float, emisor que bloquea, suelo
sin obstaculo, transformacion de luz, flags independientes, receptor desactivado,
invalidacion por luz/vertices/indices/modelo/resolucion/margen, reutilizacion al
mover la camara con volumen fijo, descarte Z antes de iluminar, respuesta distinta
de los tres modos y orden independiente para superficies opacas a distinta Z.
Se conservan las pruebas 2D y de fases anteriores. La suite se ejecuta tambien con
AddressSanitizer y UndefinedBehaviorSanitizer.

## Limites pendientes

Solo una luz direccional proyecta sombras. Volumen unico: una escena grande reduce
la densidad de texeles. No hay cascadas, iluminacion global, texturas, AO, ray/path
tracing, reflejos, refraccion, fisicas ni ventanas. Los tonos son educativos, sin
gamma ni materiales fisicamente basados. Flat aproxima tambien la componente
especular en el centroide, y Gouraud puede perder reflejos pequenos.

Las normales interpoladas se renormalizan, pero la superficie real sigue siendo
poligonal: la esfera puede revelar su teselacion, especialmente cerca de la silueta
y con sombras. Los limites de coma flotante, bias y filtrado permanecen. Los campos
derivados vista/proyeccion/luzVP y el buffer del ShadowMap son resultados del
sistema: modificarlos directamente exige invalidar/regenerar el mapa; para cambiar
el volumen se usan margen/limitesFijos/minimo/maximo.
