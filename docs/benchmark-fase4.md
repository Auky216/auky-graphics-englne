# Benchmark local — Fase 4

Ejecucion en arm64, Apple clang 21.0.0, C++17, `-O2 -Wall -Wextra -Werror -pedantic`.
Framebuffer 1000x1000, ShadowMap 1024x1024, un hilo. La escena usa Phong y el preset
de bias 0.003/0.012. No habia compilaciones ni pruebas del agente ejecutandose en paralelo.

Una pasada de calentamiento, media de tres fotogramas regenerando sombras y media
de tres reutilizando el mapa. Geometria preparada previamente. PPM, CSV y mensajes
excluidos. Son mediciones de esta ejecucion, no garantias de latencia ni una
comparativa con la version anterior del motor. La carga externa del sistema puede variar.

| Modo | Shadow pass/cache (ms) | Transformacion/clipping (ms) | Rasterizacion (ms) | Iluminacion (ms) | Total nuevo mapa (ms) | Total cache (ms) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sin_sombras | 0.000 | 0.391 | 13.341 | 30.956 | 45.495 | 45.056 |
| basico | 3.774 | 0.389 | 13.309 | 47.968 | 66.229 | 62.526 |
| pcf3 | 4.058 | 0.394 | 13.439 | 49.760 | 68.778 | 64.287 |
| pcf5 | 3.567 | 0.389 | 13.357 | 53.970 | 72.083 | 68.655 |

El mayor coste medido es la etapa de iluminacion: incluye interpolacion con
perspectiva, normalizacion, Blinn-Phong, proyeccion hacia la luz, PCF y escritura
RGB. La instrumentacion no desglosa esas operaciones internamente; no permite
atribuir todo ese tiempo exclusivamente a pow o exclusivamente a PCF.

La rasterizacion se mantiene alrededor de 13.3 ms y la pasada de sombras nueva
cuesta aproximadamente 3.6–4.1 ms en esta ejecucion. El cache elimina la pasada
de profundidad, pero conserva la verificacion O(vertices + indices) de cambios.
Los cuatro modos registran 610772 fragmentos sombreados, incluidos los que luego
pueden ser tapados por otro objeto; los modos con sombras hacen 591419 consultas.
Cada consulta realiza 1, 9 o 25 comparaciones segun la calidad.

Frente a la opcion sin sombras, habilitar sombras basicas agrega tambien la
proyeccion del receptor y la consulta del mapa, no solo la comparacion de Z.
La diferencia entre basico y PCF no debe interpretarse como coste total del sistema
de sombras. No hay una pasada Z previa de toda la escena ni ordenamiento automatico
de objetos: puede haber trabajo de sombreado por sobredibujo.

El CSV completo es `renders/fase4/benchmark.csv`. Para repetir:

```sh
bash run.sh --benchmark --resolucion=1024 --sin-abrir
```

No se emplean hilos. Las siguientes optimizaciones deberian medirse antes de
adoptarse: interpolar coordenadas de luz precalculadas en vez de multiplicar por
LightVP en cada consulta, ordenar objetos opacos de delante hacia atras y explorar
procesamiento por bloques. No se implementan ni se atribuyen mejoras a esas ideas.
