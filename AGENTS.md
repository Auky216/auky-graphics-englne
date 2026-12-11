# Estilo del proyecto

- Usar C++17 y solamente la biblioteca estandar de C++.
- Conservar los nombres en espanol y la manera de nombrar las variables existente.
- Revisar el archivo antes de modificarlo y respetar su organizacion.
- Mantener las firmas de funciones en una sola linea, siguiendo las cabeceras actuales.
- Separar funciones y grupos de declaraciones con lineas en blanco; mantener juntas las sobrecargas relacionadas en las cabeceras.
- Colocar los comentarios inmediatamente encima de la funcion o grupo que explican. Conservar los comentarios existentes y actualizarlos si cambia el comportamiento.
- En las definiciones, mantener la llave de apertura en la linea de la firma y escribir el cuerpo en lineas separadas, con sangria de cuatro espacios. Evitar compactar funciones enteras en una linea.
- Mantener una arquitectura sencilla y educativa, sin duplicar tipos ni funciones.
- Mantener el README limitado a la descripcion breve solicitada por el usuario.
- Verificar cambios de codigo con -std=c++17 -Wall -Wextra y las pruebas existentes. No realizar commits automaticamente.
- Mantener iluminacion, normales y direccion hacia la luz en espacio mundo. Usar la inversa transpuesta para normales y correccion de perspectiva para atributos; Z NDC sigue siendo afin en pantalla.
- Compartir clipping, viewport y rasterizacion entre camara y sombras. No calcular iluminacion en la pasada de profundidad.
- Documentar detalles tecnicos y mediciones en docs/, conservando el README breve. Medir sin escritura de PPM y no afirmar mejoras de rendimiento sin comparativas medidas.
