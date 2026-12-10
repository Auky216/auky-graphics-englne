# Pipeline 3D por software — Fase 3

## Ejecutar la escena de main

```sh
bash run.sh --solido
bash run.sh --alambre
bash run.sh --ambos --sin-abrir
bash run.sh --pruebas
```

El modo individual escribe `output.ppm`. `--ambos` genera `output_solido.ppm` y
`output_alambre.ppm`. `--sin-abrir` evita lanzar el visor; sin esa opcion el script
usa `open` cuando esta disponible. El ejemplo anterior sigue accesible con
`bash run.sh --2d`. El README conserva la descripcion breve del proyecto.

`main.cpp` configura la camara en `(0, 3, -7)`, con inclinacion hacia el suelo,
y dibuja un plano, un cubo rotado, una esfera y una piramide. La posicion,
rotacion, escala y colores de cada objeto se modifican en `pintarEjemplo3D()`.
El modo solido es plano, sin iluminacion; las caras del mismo objeto usan el
mismo color. En alambre se ven los triangulos, incluidas las diagonales de las
caras y las aristas posteriores.

Tambien se puede ejecutar directamente el binario:

```sh
./renderer --solido > escena.ppm
./renderer --alambre > escena_alambre.ppm
```

## Modulos y recorrido de los datos

```text
vertices locales -> modelo -> vista -> proyeccion -> clipping homogeneo
                 -> division por w -> viewport -> rasterizacion -> Z-buffer -> RGB
```

- `projection.h/.cpp`: matrices de perspectiva/ortografica, division y viewport.
- `camera.h/.cpp`: base de camara, LookAt, matriz de vista, movimiento y rotacion.
- `clipping.h/.cpp`: planos, intersecciones y recorte de segmentos/triangulos.
- `depthbuffer.h/.cpp`: vector privado de profundidades y prueba por muestra.
- `renderer3D.h/.cpp`: procesamiento de mallas y segmentos con profundidad.
- `rasterization.h`: recorridos DDA y de triangulos compartidos por 2D y 3D.

Se conservan las matrices por filas, los vectores columna y los ejes X a la
derecha, Y arriba y +Z hacia delante de la camara. La matriz combinada es
`P * V * M`: primero modelo, luego vista, luego proyeccion. Cada vertice indexado
se transforma una vez por llamada de malla; los triangulos reutilizan esos datos.
No se agrega una clase Scene ni una dependencia externa.

## Proyeccion y viewport

Para un FOV vertical en radianes, aspecto `ancho/alto`, plano cercano n y lejano f,
se define `s = 1/tan(FOV/2)`:

```text
P = [ s/aspecto  0       0             0       ]
    [    0      s       0             0       ]
    [    0      0    f/(f-n)       -n*f/(f-n)  ]
    [    0      0       1             0       ]
```

Asi `w_clip = z_vista` y `z_ndc = f/(f-n) - n*f/((f-n)*z_vista)`. El plano
cercano produce Z=0 y el lejano Z=1. X e Y NDC estan en [-1,1]. La perspectiva
requiere `0 < FOV < PI`, aspecto positivo y `0 < n < f`, con parametros finitos.

La proyeccion ortografica esta centrada en X/Y. Su diagonal es
`(2/ancho, 2/alto, 1/(f-n), 1)` y su traslacion Z es `-n/(f-n)`. Tiene el mismo
rango de profundidad, sin disminuir el tamano con la distancia.

Los constructores devuelven `false` ante parametros invalidos o coeficientes no
representables y no modifican la matriz de salida. `dividirPerspectiva()` exige
w positivo, calcula `(x/w,y/w,z/w)` y conserva `1/w`. Tambien rechaza resultados
no finitos. No sustituye al clipping.

El viewport mantiene los centros de pixeles enteros usados por el renderer 2D:

```text
x_pantalla = (x_ndc + 1) * (ANCHO - 1) / 2
y_pantalla = (1 - y_ndc) * (LARGO - 1) / 2
z_pantalla = z_ndc
```

La inversion de Y ocurre solo aqui. Tras el clipping, el renderer satura los
pequenos residuos de redondeo al rango NDC permitido.

## Camara

`Camara` contiene posicion, anguloHorizontal (yaw), anguloVertical (pitch), FOV,
plano cercano y lejano. No almacena simultaneamente una base que pueda quedar
desactualizada: frontal, derecha y arriba se calculan a partir de sus angulos.

```text
frontal = (sin(yaw)*cos(pitch), sin(pitch), cos(yaw)*cos(pitch))
derecha = (cos(yaw), 0, -sin(yaw))
arriba  = frontal x derecha
```

`crearLookAt()` calcula frontal a partir de objetivo-posicion, derecha como
`normalizar(arribaReferencia x frontal)` y arriba como `frontal x derecha`.
Esos ejes forman las primeras tres filas de V. Su ultima columna es el producto
punto negativo de cada eje con la posicion de la camara: la posicion del
observador se transforma al origen y lo que mira queda sobre +Z.

`moverCamara()` recibe desplazamientos locales en derecha/arriba/frontal y los
convierte a mundo. Incluye la inclinacion: avanzar puede cambiar Y. `rotarCamara()`
normaliza yaw y limita pitch a `+/- (PI/2 - 1e-6)` para evitar los polos.
`configurarCamara()` reutiliza la validacion de perspectiva para FOV/n/f.
Estas funciones rechazan datos no finitos y no modifican la camara al fallar.
LookAt rechaza tambien origen=objetivo o un arriba paralelo a frontal.

## Clipping antes de dividir

En coordenadas homogeneas se conserva el volumen:

```text
-w <= x <= w, -w <= y <= w, 0 <= z <= w
```

Cada plano es un Vector4 y su evaluacion es el producto de sus coeficientes con
la posicion. Una evaluacion mayor o igual a cero indica interior. Los seis valores
son `x+w`, `w-x`, `y+w`, `w-y`, `z` y `w-z`.

Para cruzar un plano, el parametro del segmento AB es:

```text
t = distanciaA / (distanciaA - distanciaB)
interseccion = (1-t) * A + t * B
```

Se usa el mismo t para los atributos. `VerticeClip` conserva posicion Vector4 y
un atributo generico Vector3; en esta fase el renderer lo inicia con la posicion
local y mantiene su informacion, aunque el color de la malla sea uniforme.
No hay texturas ni iluminacion implementadas.

Los segmentos se recortan sucesivamente por los seis planos. Los triangulos usan
Sutherland-Hodgman y producen un poligono convexo. Luego el renderer lo triangula
en abanico para el relleno; el alambre dibuja el contorno de ese poligono, sin
agregar las nuevas diagonales del abanico. Las diagonales de los triangulos
originales de la malla si aparecen.

La interseccion ordena los extremos de forma canonica para producir los mismos
valores al invertir una arista. Se ajusta la componente del plano recortado y se
ajustan las esquinas que difieren del borde por menos de 32 epsilon de maquina
relativos a la escala de la posicion homogenea. Se eliminan vertices consecutivos
exactamente iguales. Esto evita abanicos con triangulos diminutos en esquinas
compartidas, manteniendo la regla de cobertura del rasterizador sin epsilon.

La geometria detras de la camara o completamente exterior se descarta. Los casos
no finitos y los denominadores nulos se controlan. En el caso degenerado de una
posicion homogenea con w=0 que sobreviva al recorte, la division la rechaza. Una
proyeccion perspectiva valida con plano cercano positivo excluye ese caso para
los puntos de escena habituales.

## Cobertura, profundidad y atributos

El rasterizador compartido conserva el bounding box recortado, las funciones de
arista y la regla superior-izquierda. Cada muestra entera pertenece a un solo lado
de una arista compartida. Devuelve los pesos baricentricos en el orden de los
vertices originales, incluso si cambia su orientacion para recorrerlos.

El renderer 3D interpola Z NDC directamente en pantalla:

```text
z = pesoA * z_ndc_A + pesoB * z_ndc_B + pesoC * z_ndc_C
```

**Z NDC ya es afin en pantalla**. No se vuelve a dividir por el w interpolado.
Para atributos futuros, en cambio, se conserva por vertice `1/w` y `atributo/w`:

```text
inversoW = suma(peso_i / w_i)
atributo = suma(peso_i * atributo_i / w_i) / inversoW
```

El color actual es plano, por lo que no se evalua todavia ese ultimo cociente.
Los segmentos usan el DDA compartido y Z NDC lineal a lo largo del segmento en
pantalla. Los triangulos degenerados o de datos invalidos no producen muestras.

El depth buffer es un vector unidimensional privado de `double`, con indice
`y * ANCHO + x`, y utiliza `dentroDePantalla()` del framebuffer. Se inicializa y
limpia a infinito; admite Z en [0,1], incluido el plano lejano. La prueba acepta
solo valores finitos menores que el actual. Las lecturas invalidas devuelven
infinito y las escrituras invalidas se ignoran.

`iniciarFotograma()` limpia RGB y profundidad una vez; las llamadas posteriores a
`renderizarMalla()` agregan objetos al mismo fotograma. Si dos fragmentos tienen
exactamente la misma profundidad, el renderer escoge el menor RGB lexicografico.
Esto define un desempate reproducible y evita que las superficies coplanares de
diferente color dependan de cual se dibuja primero. No se usa una tolerancia de
igualdad de Z, que podria romper la transitividad. Se mantienen las limitaciones
habituales de precision flotante en superficies casi coplanares.

## Caras y modo alambre

Las mallas generadas tienen orientacion exterior segun el producto cruzado ya
documentado. Con la vista hacia +Z y el viewport con Y invertida, una cara frontal
tiene area orientada **positiva en pantalla** (recorrido horario visual).
`ConfiguracionRender3D::descartarCaras` controla ese descarte; al desactivarlo
se dibujan ambas orientaciones. Un reflejo mediante escala negativa invierte la
orientacion y puede requerir desactivar el descarte o invertir los indices.

`modoAlambre` cambia el relleno por aristas con Z-buffer. No hace una pasada
solida previa: compara profundidad solo en las muestras de las aristas y no
oculta todas las lineas que pasarian por detras de interiores sin rellenar.
La demostracion desactiva el descarte en este modo para inspeccionar la topologia.

## Costes, pruebas y limites

- Proyeccion, camara y prueba de profundidad: O(1).
- Clipping de un segmento/triangulo: O(1), con seis planos y vertices acotados.
- Limpieza de fotograma: O(ANCHO * LARGO).
- Render de malla: O(vertices + triangulos + muestras de sus bounding boxes/aristas),
  con memoria temporal O(vertices) y memoria permanente O(ANCHO * LARGO).

Las pruebas anteriores 2D y matematicas siguen ejecutandose. Las nuevas comprueban
planos cercano/lejano, perspectiva/ortografica, viewport, w invalido, parametros
invalidos, LookAt, movimiento local, limites de pitch, clipping en los seis planos,
atributos interpolados, geometria detras, limites de profundidad, culling,
triangulos degenerados, indices invalidos y segmentos.

Tambien se comprueban Z NDC con tres profundidades diferentes y una respuesta
analitica conocida, imagenes identicas al invertir el orden de dibujo, desempates
coplanares y cobertura exactamente una vez de una diagonal compartida despues de
recortar ambos triangulos por los cuatro lados de la pantalla.

Persisten imagenes estaticas y colores planos, sin antialiasing, transparencias,
ventanas, entrada, iluminacion, texturas, fisicas o carga de modelos. Se usa
`double`; coordenadas extremas y geometria casi degenerada pueden perder precision.
La precision de profundidad disminuye con la distancia en perspectiva: conviene
mantener el plano cercano lo mas lejos posible y el lejano solo tan lejos como
requiera la escena. No hay jerarquias espaciales ni optimizacion por bloques.
