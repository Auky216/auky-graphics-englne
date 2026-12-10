# Fundamentos matematicos y geometricos — Fase 2

Esta fase agrega datos y operaciones para construir un pipeline 3D despues.
No proyecta ni dibuja las mallas. El framebuffer y el renderer 2D conservan su
comportamiento. Se usan C++17 y exclusivamente cabeceras de la biblioteca estandar.

## Tipos, almacenamiento y sistema de coordenadas

`Vector4` contiene `x`, `y`, `z`, `w`. `Matrix3` y `Matrix4` contienen arreglos
fijos `double elementos[3][3]` y `double elementos[4][4]`. Estan almacenados por
filas y se acceden con `elementos[fila][columna]`. Las matrices construidas sin
valores explicitos se inicializan a cero; para identidad se usan `identidad3()` o
`identidad4()`.

Los vectores son **vectores columna** y se multiplican por la derecha:

```text
p' = M * p
C[fila][columna] = suma_k A[fila][k] * B[k][columna]
(A * B) * p = A * (B * p)
```

El almacenamiento por filas no cambia esa convencion algebraica. En `A * B` se
aplica primero B y luego A. La traslacion ocupa la ultima columna de Matrix4.

Los ejes 3D son X a la derecha, Y hacia arriba y Z positivo hacia delante de la
camara futura: un sistema zurdo. El producto cruzado conserva la formula algebraica
existente `(ay*bz-az*by, az*bx-ax*bz, ax*by-ay*bx)`. La orientacion de las mallas
se define mediante ese producto; no se presupone una regla visual de descarte de
caras para un renderer que aun no existe.

El renderer 2D sigue teniendo Y hacia abajo. La futura transformacion de viewport
debera invertir Y al pasar a pixeles; no se cambia la geometria 3D para compensarlo.

## Matrices

`matrix.h/.cpp` proporciona identidad, suma, resta, escala, producto de matrices,
producto matriz-vector, transposicion, determinante, inversa y comparacion aproximada
para ambos tamanos. Las funciones reutilizan bucles internos parametrizados solo
por el tamano del arreglo; no hay una jerarquia de clases ni asignaciones dinamicas.
Las operaciones vectoriales existentes siguen en `math_utils`.

La transposicion intercambia filas y columnas. El determinante usa eliminacion
gaussiana con pivoteo parcial, acumula los pivotes y cambia el signo por cada
intercambio de filas. Una matriz exactamente singular devuelve cero y una entrada
no finita devuelve NaN. El calculo del determinante no aplica un umbral de
singularidad aproximada.

La inversa aplica Gauss-Jordan sobre el equivalente a `[A | I]`. Cada operacion
por fila se aplica tambien a la identidad, hasta obtener `[I | A^-1]`. Para
escoger el pivote, se divide cada candidato por el mayor valor absoluto de su fila
original. Se escoge el mayor cociente y se rechaza si es menor o igual a la
tolerancia (por defecto `1e-10`). Esto evita considerar singular una matriz solo
porque todos sus elementos sean pequenos.

`invertir(matriz, resultado, tolerancia)` devuelve `false` ante un pivote nulo o
pequeno respecto de su fila, tolerancia negativa/no finita o valores no finitos en
la entrada o el calculo. En esos casos deja `resultado` intacto. Permite que ambos
argumentos sean el mismo objeto porque no escribe el resultado hasta completar
el calculo. Con tolerancia cero solo rechaza pivotes exactamente nulos, ademas de
los controles de finitud.

El pivoteo reduce errores, pero no garantiza estabilidad para cualquier matriz.
Una matriz invertible pero mal condicionada puede ser rechazada; bajar la tolerancia
no recupera precision perdida. La prueba correcta incluye comprobar tanto
`A * inversa` como `inversa * A` frente a identidad. El determinante por si solo no
es un criterio robusto de condicionamiento.

La comparacion aproximada comprueba por componente:

```text
|a - b| <= tolerancia * max(1, |a|, |b|)
```

Combina tolerancia absoluta cerca de cero y relativa para valores grandes. El
calculo normaliza antes de restar para evitar desbordamiento con signos opuestos.
Devuelve `false` ante tolerancias invalidas o componentes NaN/infinito.

Para un tamano general n, suma/escala/transposicion cuestan O(n²); producto,
determinante e inversion cuestan O(n³). La memoria auxiliar es como maximo O(n²).
En esta API n solo puede ser 3 o 4: el coste y la memoria estan acotados, O(1).

## Transformaciones

`Transformacion` contiene `posicion`, `rotacion` y `escala`; sus valores iniciales
son `(0,0,0)`, `(0,0,0)` y `(1,1,1)`. La rotacion se expresa en **radianes**;
para grados se reutiliza `gradosARadianes()`.

Las matrices de rotacion se definen explicitamente con `c = cos(angulo)` y
`s = sin(angulo)`:

```text
Rx = [ 1  0  0 ]   Ry = [ c  0  s ]   Rz = [ c -s  0 ]
     [ 0  c -s ]        [ 0  1  0 ]        [ s  c  0 ]
     [ 0  s  c ]        [-s  0  c ]        [ 0  0  1 ]
```

Son los bloques superiores 3x3 de matrices homogeneas 4x4. A +90 grados, Rx lleva
+Y a +Z, Ry lleva +Z a +X y Rz lleva +X a +Y. Esas relaciones fijan el sentido sin
ambiguedad. La matriz de escala usa los factores en la diagonal. La de traslacion
usa `(tx, ty, tz)` en la ultima columna. La ultima fila afin es `(0, 0, 0, 1)`.

```text
M = T * Rz * Ry * Rx * S
```

Se escala el punto local, se rota sobre X, luego Y, luego Z y finalmente se
traslada. Son rotaciones sobre los ejes fijos de ese sistema. Cambiar el orden
cambia el resultado: por ejemplo, `S * T` tambien escala la traslacion.

```cpp
Transformacion objeto;
objeto.posicion = {0, 0, 5};
objeto.rotacion.y = gradosARadianes(90);
objeto.escala = {2, 1, 1};
Matrix4 matriz = componerTransformacion(objeto);
Vector3 punto = transformarPunto(matriz, {1, 0, 0});
Vector3 direccion = transformarDireccion(matriz, {0, 0, 1});
```

`transformarPunto()` usa `w = 1`: aplica tambien la traslacion.
`transformarDireccion()` usa `w = 0`: la traslacion no participa. La escala si afecta
a las direcciones y no se normalizan automaticamente. Ambas funciones esperan
**matrices afines**, sin comprobar esa precondicion; descartan w, no hacen division
homogenea ni sirven como proyeccion perspectiva. Para conservar w se utiliza
`multiplicar(Matrix4, Vector4)`.

Las normales bajo escala no uniforme necesitaran la inversa transpuesta del bloque
lineal, no simplemente `transformarDireccion()`. Una escala cero es valida para
transformar, pero genera una matriz singular. Una escala negativa permite reflejos
y puede invertir la orientacion de los triangulos.

## Mallas y geometria

`Vertice` contiene solo una `posicion` Vector3. `Triangulo` contiene tres indices
base cero en un `std::array`. `Malla` contiene un vector de vertices y un vector de
triangulos indexados. Se evita guardar simultaneamente indices planos y triangulos
porque serian dos representaciones redundantes de la misma informacion.

Las funciones no tienen acceso al framebuffer:

| Funcion | Geometria | Conteos |
| --- | --- | --- |
| `generarPlano(ancho, profundidad)` | XZ, centrado, normal +Y | 4 vertices, 2 triangulos |
| `generarCubo(lado)` | Centrado en el origen | 8 vertices, 12 triangulos |
| `generarPiramide(ancho, profundidad, altura)` | Base XZ en y=0, cuspide en y=altura | 5 vertices, 6 triangulos |
| `generarEsfera(radio, sectores, franjas)` | Centro en el origen, polos en Y | `2 + sectores*(franjas-1)` vertices, `2*sectores*(franjas-1)` triangulos |

Los parametros de dimensiones deben ser finitos y mayores que cero. La esfera
requiere al menos tres sectores longitudinales y dos franjas entre los polos.
Los parametros invalidos o una geometria degenerada/no representable devuelven
una malla vacia. Se comprueba que los conteos y las reservas sean representables;
una reserva permitida puede aun fallar por falta de memoria, lanzando la excepcion
normal de la biblioteca estandar. No se impone un limite artificial de resolucion.

La parametrizacion de la esfera es:

```text
x = radio * sin(theta) * cos(phi)
y = radio * cos(theta)
z = radio * sin(theta) * sin(phi)
theta = PI * franja / franjas
phi   = 2 * PI * sector / sectores
```

Se crean solo los anillos interiores `1 <= franja < franjas`, un polo norte y uno
sur. Los anillos consecutivos se unen con dos triangulos por celda; cada sector
forma un solo triangulo con cada polo. El sector siguiente usa modulo para cerrar
la costura sin vertices duplicados. Asi no se crean las celdas de area cero que
aparecerian si cada sector repitiera los polos.

Para cada triangulo `(a,b,c)`, `(b-a) x (c-a)` apunta hacia fuera en las mallas
cerradas generadas. `validarMalla()` comprueba coordenadas finitas, indices dentro
del vector, tres indices diferentes y area no nula/finita. No comprueba por si sola
que una malla arbitraria sea cerrada, consistente o libre de autointersecciones.
Las pruebas de los generadores si verifican orientacion exterior y que cada arista
de las superficies cerradas aparece dos veces en sentidos opuestos.

Plano, cubo y piramide cuestan O(1). Esfera cuesta O(sectores * franjas) en tiempo
y memoria, incluida su validacion final. `validarMalla()` cuesta
O(vertices + triangulos) y memoria auxiliar O(1). Las pruebas de conectividad usan
un mapa de aristas; ese coste corresponde a las pruebas, no al generador.

## Validacion y siguientes pasos

```sh
bash run.sh --pruebas
bash run.sh --sin-abrir
```

El script enlaza `tests/*.cpp`, conserva el unico `main()` de pruebas y ejecuta
las pruebas 2D junto con `pruebas3D.cpp`. Estas ultimas comprueban resultados
conocidos, ambos ordenes de productos, inversas, matrices singulares, tolerancias,
rotaciones positivas/negativas, composicion completa, indices, radios, orientacion,
costura y polos. Incluyen esferas con la resolucion minima y diferentes
subdivisiones. El ejemplo 2D sigue produciendo la misma imagen.

Limites pendientes: aritmetica `double` sin precision exacta, posibles
subdesbordamientos/desbordamientos extremos, angulos Euler con sus limitaciones
habituales y ausencia de un pipeline de proyeccion. Las operaciones basicas de
matrices y las transformaciones esperan datos finitos en un rango representable;
no saturan resultados. La inversion y los generadores si comunican sus fallos
segun los contratos anteriores.

No se implementan renderer3D, camara, depth buffer, iluminacion, normales
almacenadas, texturas, materiales, carga OBJ, fisicas ni ventanas en esta fase.
