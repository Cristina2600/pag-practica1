### Extensiones para la ejecucion en visual studio y no en clion

- **C/C++** (Microsoft) 
- **CMake Tools** (Microsoft)¡
- **CMake** (twxs) —

 **Importante:** desinstala *C/C++ Runner*, desactívala para este entorno de trabajo ya que invoca `g++` sin leer el `CMakeLists.txt`, por lo que no encuentra los includes de GLAD ni GLFW, y produce errores al no encontrar las rutas

### Configuración de vcpkg

El archivo `.vscode/settings.json` incluye la ruta a vcpkg para que CMake pueda encontrarlo:

```json
{
  "cmake.configureArgs": [
    "-DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake"
  ]
}
```

### Como compilar y ejecutar en visual code studio


1. `Ctrl+Shift+P` → **CMake: Configure**. Si pregunta por un kit, seleccionar el
   compilador GCC de MSYS2/UCRT64.
3. `Ctrl+Shift+P` → **CMake: Build** para compilar el poryecto.
4. `Ctrl+Shift+P` → **CMake: Run Without Debugging** para ejecutarlo.

También se puede compilar y ejecutar desde los botones **Build** y **▶** de la barra inferior, equivaldran a los comandos anteriores.


## Ejercicio de reflexión

### El problema

GLFW espera normalmente firmas concretas, no cpn firmas pertenecientes a C, por ejemplo:

```cpp
void window_refresh_callback(GLFWwindow *window);
```

Por lo que no se admiten métodos de como `PAG::Renderer::refrescarVentana()`
ya que un método lleva un puntero oculto a `this` que no espera
GLFW.

### La solución

La solución es separar dos capas:

1. **PAG::Renderer** aquí tendremos toda la lógica para dibujar (por ejemplo,
   `refrescarVentana()`), y no sabe nada de GLFW ni fuera de la lógica de
   dibujado, así será completamente desacoplada y reutilizable. 

2. Un módulo que se encargará de:
   - Crear la instancia de `PAG::Renderer`.
   - Guardar un puntero para acceder desde las funciones, como `glfwSetWindowUserPointer(window, renderer)`.


```cpp
   void window_refresh_callback(GLFWwindow *window)
   {
       auto *renderer = static_cast<PAG::Renderer*>(glfwGetWindowUserPointer(window));
       renderer->refrescarVentana();
   }
```

Aquí se puede observar:

- `glfwGetWindowUserPointer(window)` le pregunta a la ventana para que le devuelva un `void*` (un puntero genérico ya que GLFW no sabe qué clase es).
- `static_cast<PAG::Renderer*>(...)` el static cast realmente le dice al compilador que el tipo será `PAG::Renderer*`", y así llamar a sus métodos con normalidad.

Con `glfwSetWindowUserPointer` evitamos una variable global, ya que el
puntero apuntará a la ventana de GLFW y se recupera con `glfwGetWindowUserPointer(window)` que devuelve el puntero genérico así si en algún momento tuvieras varias ventanas abiertas a la vez, cada una podría tener su propio renderer asociado. Con una variable global solo podrías tener un renderer "activo" para toda la aplicación.

### Diagrama de clases 
![diagrama](MAIN.png)


# Práctica 2: patrones Singleton y Observador
### Cambios realizados respecto a la Práctica 1

Creamos la clase renderer usando el patron singleton, que centraliza todas las llamadas a OpenGL. main.cpp ya no llama a ninguna función de OpenGL directamente, solo a GLFW, GLAD y Renderer.
Comenzamos a trabajar con Dear ImGui como biblioteca de interfaz, encapsulada en la clase GUI (también Singleton), que centraliza toda la comunicación con ImGui.
Añadimos el patrón Observador para comunicar los cambios de la interfaz a Renderer, gracias a la interfaz PAG::Listener y el método wakeUp() que tendrá parámetros variables para que en un futuro podamos trabajar con distintos casos.
Ahora mostraremos los mensajes que antes estaban en la consola en una ventana flotante de ImGui.
El bucle principal ahora será continuo ya que Dear ImGui debe reconstruirse en cada fotograma.

### Patrón Singleton

Una clase tendrá una única instancia en toda la ejecución, accesible desde cualquier lugar. Se implementa con:

Un atributo static privado, puntero a la propia clase, la unica instancia.
Un constructor privado, que impide crear objetos desde fuera de la clase.
Un método público y estático getInstancia() el cual verifica si ya se ha creado o crea el objeto. Esto es importante porque Renderer necesita que ya exista un contexto OpenGL activo antes de poder configurarse.


### Patrón Observador

Cambiamos el funcionamiento para notificar a los listeners cuando el color del fondo cambia sin que esos objetos estén constantemente preguntando si algo ha cambiado.
 En su lugar, es el propio objeto observado quien avisa activamente en el instante exacto del cambio.

Implementacion:

Listener: interfaz implementada mediante una clase abstracta con un único método virtual puro, wakeUp, que deben implementar todos los observadores.
WindowType: enum que identificará el tipo y por tanto origen de cada notificación.
GUI: será sujeto observable. Tiene un vector<Listener*> _listeners con los observadores suscritos. Cuando el el color del fondo sea modificado, llamará a wakeUp en cada observador suscrito.
Renderer: hereda de Listener e implementa wakeUp, procesando la notificación según el WindowType recibido y actualizando su color de fondo interno.

La suscripción se realiza en main.cpp:

Dear ImGui es una biblioteca de interfaz sin objetos persistentes entre fotogramas, en cada vuelta del bucle principal se vuelve a "describir" la interfaz completa. Por este motivo, el dibujado de la interfaz pasa a depender de un bucle continuo, en lugar de eventos de refresco de GLFW.

Toda esta comunicación queda encapsulada en GUI, de forma que si en el futuro se cambiara de biblioteca de interfaz, solo habría que modificar esa clase.

### Diagrama de clases 
![alt text](UML-P2.png)

Gui tendrá una lista de objets de tipo listener dentro de una lista, cada vez que el color de fondo sea cambiado, recorrerá esta lista y notificará a todos los sucritos mediante la función wakeup. Listener se encuentra implementado en renderer por lo que al recibir la notificación actualizará el color interno llamando a glClearColor

# Práctica 3: Renderizando nuestro primer triángulo

## Cambios realizados respecto a la Práctica 2

- `PAG::Renderer` incorpora los identificadores necesarios para gestionar
  shaders y geometría en la GPU (`idVS`, `idFS`, `idSP`, `idVAO`, `idVBO`,
  `idVBOColores`, `idIBO`).
- Ahora creamos, compilamos y enlazamos los shaders en
  `creaShaderProgram`, creando un modelo básico `creaModelo`: un triángulo definido en coordenadas canónicas.
- El código GLSL se ha movido a ficheros de texto (`shaders/pag03-vs.glsl` y
  `shaders/pag03-fs.glsl`), que `Renderer` (`leerFichero`). 
  El `CMakeLists.txt` copia la carpeta `shaders/` junto al ejecutable con cada build.
- Se ha añadido comprobación de errores (ejercicio 2) en la compilación y el enlazado de
  los shaders. `Renderer` lanzará una excepción (`std::runtime_error`) con el mensaje 
  de error que devuelve el driver de OpenGL (se registra en el log).
   `main.cpp` captura esa excepción y envía el mensaje a la ventana "Mensajes"
   de la interfaz.
- Para el apartado opcional hemo añadido un segundo atributo de vértice con el color, 
  para que el vertex shader se lo pase al fragment shader y este lo asigne al fragmento. 
  Así tendremos un triángulo con un gradiente de color.
  Se incluyen las dos versiones que pide el enunciado: VBOs no entrelazados
  (activa) y un único VBO entrelazado (comentada en el mismo método).
- Hemos resuelto el problema al redimensionar la ventana con la proporciones
  del triángulo aplicando una matriz de corrección de aspecto en el vertex shader,


La separación de responsabilidades establecida en la Práctica 2 se
mantiene sin cambios: `main.cpp` sigue sin contener ninguna llamada a
OpenGL. Toda la lógica nueva (shaders, geometría, matriz de corrección)
vive dentro de `PAG::Renderer`, que sigue siendo la única clase que habla
con la API gráfica.


## Gestión de errores de shaders

Un error de sintaxis no provoca ningún error de compilación del proyecto; sin
comprobación explícita, el único síntoma visible sería que el triángulo no
aparece, sin ninguna pista del motivo.

`Renderer::compilarShader` realiza comprobaciones cada vez que refresca la pantalla 
tras cada `glCompileShader` mediante la funcion `Renderer::creaShaderProgram`.
Si alguna comprobación falla, se recupera el mensaje de error del driver,
se liberan los recursos ya creados para no dejar objetos a medias en la GPU, y se lanza una
excepcion de tipo `std::runtime_error` con el mensaje.
`main.cpp` captura la excepción con un `try/catch` alrededor de la creación del shader program y del modelo,
reenviando el mensaje a la ventana "Mensajes" de la interfaz.

Para poder demostrar este funcionamiento `Renderer.h` incluye una constante `FORZAR_ERROR_DEMO`, 
que al activarse introduce una línea de GLSL inválida en el fragment shader, provocando un error de compilación
reproducible.

## Respuesta a la pregunta 5 

Si redimensionas la ventana de la aplicación, el triángulo
se deforma. ¿A qué se debe este comportamiento?

La geometría del triángulo está definida en coordenadas canónicas, es decir, 
el rango [-1, 1] en los ejes X e Y, y el vertex shader no
aplica ninguna transformación: copia la posición de cada vértice
directamente a `gl_Position`. OpenGL toma esas coordenadas y las estira
para ocupar todo el *viewport*, cuyo tamaño se ajusta en vez que se redimensiona
con `glViewport`. Si la ventana no mantiene la proporción (ancho/alto) con la que se definió la geometría, el
estiramiento aplicado en el eje X es distinto al aplicado en el eje Y, y el triángulo se deforma.

Para solucionar este problema eviaremos al vertex shader una matriz de escalado que compensa esa
diferencia: si la ventana es más ancha que alta, se reduce la coordenada
X en la misma proporción en que el viewport la va a estirar de más; si es
más alta que ancha, se reduce la Y. La matriz se construye manualmente
como un array de 16, en el orden que espera OpenGL

Despues `_aspect` se actualizará en `Renderer::redimensionar` cada vez que cambia el
tamaño de la ventana, y la matriz se recalcula en cada `refrescar()` con `glUniformMatrix4fv`.

## Diagrama de clases (UML, ampliación de la Práctica 2)

![alt text](UML-P3.png)

`PAG::Renderer` sigue siendo la única clase que interactua con OpenGL y GLSL.
`main.cpp` la invoca a través de sus métodos públicos y captura las
excepciones, reenviando el mensaje a `PAG::GUI` para
mostrarlo en la ventana de mensajes, sin que `Renderer` necesite conocer
dónde ni cómo se muestra ese mensaje.


# Práctica 4: Gestionando shader programs

## Cambios realizados respecto a la Práctica 3

- Separamos la lógica de los shaders en `PAG::ShaderProgram` (`ShaderProgram.h/.cpp`) 
  encapsulando todo el ciclo de vida de un shader program: 
  leer los ficheros GLSL, compilar cada shader, enlazar el programa, activarlo,
  comprobar si está listo y liberar los recursos.
- Quitamos la lógica de `PAG::Renderer`, junto con los identificadores `idVS`, `idFS` e
  `idSP` teniendo ahora solo el atributo `std::unique_ptr<ShaderProgram> _shaderProgram`
  y lo utiliza, sin saber cómo se compila un shader.
- `Renderer::creaShaderProgram` ahora solo cargará el shader y cuida la relación de aspecto ya definida.
- Nueva ventana "Shader Program" en la interfaz, creada en `GUI::dibujarControles`, con una caja de
  texto (`ImGui::InputText`) para el nombre base de los shaders y un botón "Load" (`ImGui::Button`).
  El texto se guarda en el atributo `_nombreShader` de `GUI`.
- Ahora al enum de WindowType añadimos el valor shaderprogram para poder manejar los distintos shaders.
- `main.cpp` ya no indica el nombre de ningún shader en el código. Solo crea el modelo, y el
  triángulo aparece cuando el usuario carga un shader desde la interfaz.

- En esta prácticas los cambios han sido mínimos, tan solo separar la lógica de los shaders y añadir la nueva ventana con la lógica para usar distintos shaders

## Diagrama de clases
![alt text](UML-P4.png)

`PAG::Renderer` sigue siendo la única clase que dibuja con OpenGL, pero ahora delega la gestión
de los shaders en `PAG::ShaderProgram`, con la que tiene una relación de composición.
`PAG::GUI` notifica la carga a través de `Listener`, sin conocer ni a `Renderer` ni a `ShaderProgram`.


# Práctica 5: La cámara virtual

## Cambios realizados respecto a la Práctica 4

- En este caso añadiremos la biblioteca GLM, añadiendo su lectura desde CMakeLists.

- Implementamos la clase `Camera` como cámara virtual, tendrá parámetros de posición, punto al que mira,
vector up, angulo de visión horizontal, los planos z near y z far y el viewport además calcula las matrices de visión y proyección. Implementaremos los movimientos pan, tilt, dolly, crane, orbit y zoom.

- Nuevo enum `CameraMovement.h` para identificar el tipo de movimiento seleccionado:
 `Zoom, Pan, Tilt, Dolly, Crane, Orbit`.

- `WindowType` tendrá 3 nuevos valores: `CameraSelect` (para elegir el tipo de movimiento),
 `CameraMove` (se pide un movimiento en horizontal y vertical) y `CameraZoom`
  (acercaremos o separaremos la vista de la cámara).
- En el render ahora registraremos un atributo `Camera`, el tipo de movimiento actual
  `_movimiento` y el identificador del uniform. En `refrescar()` calcula la matriz
  proyección · visión, y se la envía al vertex shader con `glUniformMatrix4fv`. 

- Los shaders  `pag05` usan ahora el uniform `mat4 matrizMVP` en lugar de
  `correccionAspecto`: `gl_Position = matrizMVP * vec4(posicion, 1.0)`. Los fragment shaders no cambian.

- Necesitaremos una nueva ventana **"Camera"** con un desplegable para elegir
  el movimiento y los controles correspondientes

- Movimiento de cámara con el ratón estan definidos en `main.cpp` mediante sus callbacks correspondientes

- Se mantiene el funcionamiento anterior: el triángulo se sigue mostrando y la rueda del ratón
  cambia el color de fondo.


## Cómo funciona la cámara

La cámara se declara inicialmente en la posición (0, 0, 3), mirando al origen, con `up = (0, 1, 0)`, un ángulo
de visión horizontal de 60°, `zNear = 0.1` y `zFar = 100`. 

En el vertex shader se aplica `matrizMVP = proyección · visión` (la matriz de modelo es la
identidad por ahora, porque el triángulo no se transforma). Importa el orden: primero se aplica
la visión y después la proyección. Los ángulos se pasan a radianes con `glm::radians`.

### Movimientos

| Movimiento | Qué hace | Cómo se calcula |
|---|---|---|
| Pan | Panorámica horizontal | Rota el punto de mira alrededor de la posición, eje `v` |
| Tilt | Panorámica vertical | Rota el punto de mira alrededor de la posición, eje `u` |
| Dolly | Traslación en el plano XZ | Suma el mismo desplazamiento a la posición y al punto de mira |
| Crane | Traslación en el eje Y | Suma (0, dy, 0) a la posición y al punto de mira |
| Orbit | Giro alrededor del punto de mira | Rota la posición respecto al punto de mira: longitud (eje Y) y latitud (eje `u`) |
| Zoom | Acercar o alejar | No se mueve la cámara: cambia el ángulo de visión horizontal (entre 10° y 120°) |



## Decisiones de diseño

- **Una clase propia para la cámara**, en vez de poner los cálculos en `Renderer`, para
  respetar la separación de código y rol que toma cada una de las clases y para que en el futuro
  puedan existir varias cámaras.

- **cámara en grados**: los métodos reciben grados y convierten a radianes internamente.

## Diagrama de clases (UML, ampliación de la Práctica 4)

![alt text](UML-P5.png)

`PAG::Renderer` tiene una relación de composición con `PAG::Camera` (como ya la tenía con
`PAG::ShaderProgram`) y usa el enum `CameraMovement`. `PAG::GUI` también usa `CameraMovement`
para el desplegable, y notifica los cambios a través de `Listener` sin conocer a `Renderer` ni
a `Camera`.

# Práctica 6: Gestionando modelos 3D

## Cambios realizados respecto a la Práctica 5

- Hemos creado la clase `Model`: cada modelo tendrá su geometría (posiciones y colores),
  sus indices, su propio VAO con sus VBOs e IBO, y su transformación de modelado.
  Es quien crea, dibuja y libera sus recursos en la GPU que salen de `Renderer`, que ya no sabe nada de la geometría.

- Nueva estructura `Transformacion` con `posicion`, `rotacion` (grados) y `escala`.
  La matriz de modelado se calcula en `Model::actualizarMatrizModelado` como `M = T · Rx · Ry · Rz · S`.

- Carga de ficheros OBJ con Assimp (`Model::cargarOBJ`).
  Se recorre el árbol de nodos (`procesarNodo`) y todas las mallas del modelo se concatenan en
  un único VAO (`procesarMalla`), desplazando los índices de cada malla tantos vértices como
  hubiera ya acumulados.

- Como todavía no hay luces, el color de cada vértice se calcula a partir de su normal
 y los OBJ se dibujan como un alambre (`glPolygonMode(GL_LINE)`).

- `Renderer` ahora tendrá un vector de modelos activando el shader en refrescar,
  para calcular `P·V` una sola vez y, para cada modelo, envía `P·V·M` al uniform
  `matrizMVP`

- Colocamos los modelos sin que se solapen: `siguientePosicion` los reparte
  en una rejilla de 3 columnas (centro, derecha, izquierda) con un contador creciente
  (`_huecosUsados`), de forma que al eliminar un modelo el siguiente no cae sobre otro que ya exista.

- Dos ventanas nuevas de ImGui, cada una en su clase`:
  - `ModelWindow` : botón que abre el selector de ficheros, lista de modelos y botón de eliminar.
  - `TransformWindow` ("Transformaciones"): combo para elegir modelo y controles
    de traslación, rotación y escala, con un botón para reiniciar rotación y escala.

- `WindowType` añade tres nuevos valores: `ModelLoad`, `ModelDelete` y `ModelTransform`.
  `GUI::anadirListener` reenvía el listener a las dos ventanas nuevas.

- Gestión de errores: `Model::cargarOBJ` lanza `std::runtime_error` si Assimp falla o el modelo
  no tiene triángulos, `Renderer::cargaModelo`

## Decisiones de diseño

- Cada modelo tiene su propio VAO definido por el Model y al llamar al destructor esto es lo que primero se borra y luego los buffers, porque el VAO no borra los buffers.

- Usamos `unique_ptr<Model>` en el vector: evitando así copias del modelo que pueda causar problemas 
  con los identificadores y hace que `erase` destruya el modelo y libere su memoria de vídeo automáticamente.

## Diagrama de clases (UML, ampliación de la Práctica 5)

![alt text](<UML-P6 (2).png>)



# Práctica 7: Subrutinas GLSL y materiales

## Cambios realizados respecto a la Práctica 6

- Implementamos la nueva clase `Material` con las propiedades necesarias para el color de las luces: color ambiente, color difuso, color especular y exponente especular. Cada propiedad tiene su getter y su setter.
- `Model` tiene ahora un atributo `Material _material` con `getMaterial` y `setMaterial`. Cada modelo
  tiene su propio material.
- Ahora vamos a distinguir el `ModoVisualizacion` para saber si trabajamos los modelos como solidos o modo alambre.
- `Model` ya no decide cómo se dibuja ahora solo se ocupa de su geometría.
- `Renderer` guarda el modo de visualización (`_modo`) y en `refrescar()` llama a `glPolygonMode`
  (`GL_LINE` o `GL_FILL`), activa la subrutina correspondiente y envía al shader el color difuso del
  material de cada modelo.
- `ShaderProgram` activará las subrutinas
- Nuevos shaders `pag07-vs.glsl` y `pag07-fs.glsl`. Los shaders anteriores no se tocan, así que `pag05`
  sigue funcionando.
- `WindowType` añade `ModelMaterial`, `RenderMode` y `WireColor`.
- Nueva clase `MaterialWindow`, que edita el material del modelo elegido y notifica al `Renderer`.
- La interfaz se reorganiza en un único panel.

## Materiales

Para poder calcular iluminación, cada superficie debe indicar cómo responde a la luz. Se guardan
las cuatro propiedades del modelo de Phong: color de reflejo de la luz ambiental, color base del objeto (difuso), color del brillo (especular), concentracion del brillo (exponente).

Por ahora solo el color difuso se utiliza para pintar (en modo sólido). El resto se almacena y se edita, pero
no tiene efecto visible hasta que se implementen las luces.

## Subrutinas GLSL

Las GPU no gestionan bien los condicionales, así que evitamos un `if (modo == ALAMBRE)` en el fragment shader.
Alternativas:

  Subrutinas GLSL: un único programa con varias implementaciones de una misma función,
   y la implementación se elige desde C++ antes de dibujar, igual que un puntero a función.

El fragment shader `pag07-fs.glsl` sigue los cuatro pasos de las subrutinas:

1. Tipo: `subroutine vec4 fCalcularColor();`
2. Uniform asociado: `subroutine uniform fCalcularColor uMetodoColorElegido;`
3. Implementaciones: `colorAlambre` (devuelve `uColorAlambre`) y `colorSolido` (devuelve `uColorDifuso`).
4. Llamada en `main`: `colorFragmento = uMetodoColorElegido();`

Desde C++, `ShaderProgram::activarSubrutina` obtiene el índice por nombre y lo activa. Hay dos
precauciones:

- El programa debe estar activo con `glUseProgram` antes de activar la subrutina.
- La selección se guarda en el estado del programa y se pierde al cambiarlo o reenlazarlo, por eso
  se activa en cada fotograma, dentro de `Renderer::refrescar`.

Si el shader cargado no tiene la subrutina (por ejemplo `pag05`), `activarSubrutina` devuelve `false` y no
lanza excepción, porque se ejecuta 60 veces por segundo. Así la aplicación sigue funcionando como antes
con los shaders antiguos.


## Decisiones de diseño

- Implementamos la clase Material y no como cuatro atributos sueltos en Model, así es un único objeto con todos los atributos que deben ir juntos
- El material se pasa por valor en `Model`. El guion indica que podremos asignar el mismo material
  a varios modelos, pero también pide "asignar y cambiar el material de cada modelo". Con una copia por
  modelo, cambiar uno nunca afecta a otro.
- Ahora visualizar en alambre o en solido se maneja en renderer ya que es un estado global y podría el ultimo modelo imponer su modo al resto de modelo
- Tenemos las subrutinas en shaderProgram para que renderer no tenga que comunicarse con Opengl
-Los errores se muestran en la seecion de mensajes con un out of range en renderer al cargar modelos


## Apartados extra

### 1. Reorganización de la interfaz en un único panel

Con la cantdad de ventanas que teniamos hasta el momento, la interfaz comenzaba a mostrarse desorganizada y dificil de manejar por lo que optamos por organizarlo todo en una sola columna

- **Fondo**
- **Shader Program**
- **Camera**
- **Modelos** (cargar y eliminar; dentro, un desplegable **Transformaciones**)
- **Material** (dentro: **Propiedades del material**, **Visualizacion** y **Luces**)
- **Mensajes**

### 2. Color del alambre editable

El guion pide un color fijo para el modo alambre. Como mejora, el color se puede cambiar desde
Material > Visualizacion con un selector "Color alambre" (rojo por defecto):

- `pag07-fs.glsl` añade `uniform vec3 uColorAlambre`, que devuelve la subrutina `colorAlambre`.
- `Renderer` guarda `_colorAlambre`, busca el uniform en `creaShaderProgram` y lo envía en `refrescar`.
- Nuevo valor `WindowType::WireColor` (argumento `float*`). Se creó un valor distinto de `RenderMode`
  porque cada `case` de `wakeUp` lee un tipo de argumento concreto (`RenderMode` lee un `int`, `WireColor` un
  `float*`) y mezclarlos provocaría comportamiento indefinido.
- Si el shader no tiene el uniform (`pag05`), su localización es `-1` y OpenGL ignora el envío.



## Diagrama de clases

![alt text](pag_07.png)

`PAG::Model` tiene una relación de composición con `PAG::Material`. `PAG::Renderer` usa la enumeración
`PAG::ModoVisualizacion` y sigue siendo propietario de los modelos, la cámara y el shader program.
`PAG::GUI` compone las tres ventanas de contenido (`ModelWindow`, `TransformWindow` y `MaterialWindow`), que
notifican a los `Listener` mediante `WindowType`.




# Práctica 8: Iluminación y sombreado

## Cambios realizados respecto a la Práctica 7

- Hemos introducido un nuevo enum para los tipos de luces introducidos en esta práctica, y nueva clase `Luz`.
  Tendrá todos los datos posibles de una luz (`Ia`, `Id`, `Is`, posición, dirección, ángulo `gamma`,
  exponente `s` y coeficientes de atenuación `kc`, `kl` y `kq`). 
- En la clase `Renderer` guardaremos un vector que contenga objetos de la clase luz
- Ahora será la clase `Model` quien envie al shader los vectores normales en lugar de colores por vértice ya que el color sale  del material.
- Hemos creado un nuevo shader `pag08-vs.glsl` y `pag08-fs.glsl`: hemos implementado el modelo de Phong en espacio de visión, y una subrutina por tipo de luz.
- `Renderer::refrescar` lo que hacemos es realizar una pasada por luz que añadamos y luego se unifican mediante blending, este proceso se divide en `aplicaLuz` (configura el shader para una luz) y `dibujaModelos` (dibuja la geometría).
- Para poder realizar este proceso necesitabamos el uso de opengl en blender`Renderer::inicializarOpenGL` activa `GL_BLEND` y `glDepthFunc(GL_LEQUAL)`.
- `WindowType` añade `LightAdd`, `LightRemove` y `LightModify` para manejar todos los botones de la ventana correspondiente.
- Nueva clase `LightWindow`, que rellena la sección **Luces** del panel: lista, alta, baja y edición de luces.
- Mejora de la colocación de modelos (sustituye al reparto de la Práctica 6): cuadrícula 3x3 y modelos normalizados
  (ver apartados extra).

## Decisiones de diseño

- Siguiendo las recomendaciones del guion tenemos una clase completa dedicada a la luz para así poder cambiar los tipos de luces en tiempo de ejecucion y poder mantener las luces anteriores a los cambios
- **`aplicaLuz` y `dibujaModelos` separadas**: debemos combinar ambas en cada vuelta al bucle decidido por renderer quien define el orden.
-Hemos implementado la normal orientada al observador y la inversa si es una cara trasera, siguiendo el modelo de bumo mapping
- **Dirección nula protegida**: si la dirección de la luz es (0, 0, 0), `Renderer` usa (0, 0, -1) para que no haya luces extrañas o nulas

## Apartados extra

### 1. Cuadrícula 3x3 y modelos normalizados

Los modelos se cargaban demasiado cerca unos de otros y podían cortarse entre sí. Ahora:

- Cada modelo se **normaliza** al cargarlo: se escala y centra en el origen para que quepa en una esfera de
  diámetro 1. La escala es uniforme, así que no modifica la dirección de las normales.
- Se colocan en una **cuadrícula de 3x3** en el plano XY. Cuando se llena una capa, las siguientes se apilan hacia
  atrás en el eje Z, con el mismo reparto en X e Y. Al eliminar un modelo, su hueco se reutiliza (`_huecoModelo`,
  `primerHuecoLibre`).

### 2. Orientación de la normal y reflexión como en las diapositivas

`normalVisible()` invierte la normal en las caras traseras y `difusaYEspecular` usa `max()` en las reflexiones
difusa y especular, igual que los ejemplos de las diapositivas.

### 3. Panel único de la interfaz

La sección **Luces**, que en la práctica 7 era un marcador, se completa con `LightWindow`, manteniendo la
organización en un único panel de secciones desplegables.

### 4. Atenuación con la distancia

Una fuente de luz real pierde intensidad con la distancia. Se ha añadido la atenuación clásica, que multiplica la
reflexión difusa y la especular de las luces **puntual** y **foco**:

```
atenuacion = 1 / (kc + kl · d + kq · d²)
```

donde `d` es la distancia del fragmento a la luz y `kc`, `kl` y `kq` son los coeficientes constante, lineal y
cuadrático. Detalles de la implementación:

- `Luz` guarda `kc`, `kl` y `kq` (por defecto `1, 0, 0`, que da un factor 1 y deja la imagen exactamente como
  sin atenuación) y `usaAtenuacion()` indica cuándo tiene sentido: solo en puntual y foco. La luz **direccional**
  no se atenúa (sus rayos son paralelos, como si la fuente estuviera infinitamente lejos) ni la **ambiente**
  (no tiene posición).
- `Renderer::aplicaLuz` envía los tres coeficientes con `setUniform`, y el fragment shader calcula la distancia con
  `length(uPosicionLuz - posicionVision)`. La distancia se mide en espacio de visión, que es una transformación
  rígida del mundo: conserva las distancias.
- La atenuación no se aplica a la reflexión ambiente, porque esta representa luz que ya llega rebotada por toda la
  escena y no depende de la posición de la fuente.
- El denominador está protegido con `max(..., 0.0001)` para evitar una división por cero, y la interfaz no permite
  `kc` menor que 0.01.
- `LightWindow` muestra tres controles (**kc**, **kl** y **kq**) en las luces puntual y foco.
- Es un extra: no lo pide el guion de la práctica. Al estar desactivado por defecto, la aplicación se comporta
  como pide el guion hasta que el usuario cambia los coeficientes. Valores para probar con la escena por defecto:
  `kc = 1`, `kl = 0.1`, `kq = 0.05`.

## Diagrama de clases

![alt text](UML-P8.png)


# Práctica 9: Texturas

## Cambios realizados respecto a la Práctica 8
- Hemos creado la clase textura que mediante LodePong carga una imagen en png, tenemos un metodo para darle la vuelta y
  creamos la textura con la imagen en Opengl creando un objeto y dandole una unidad de textura
- En model tenemos las coordenadas de la textura ya que estas se aplican sobre los modelos por lo que usamos un VBO nuevo y ademas guardamos si el modelo tiene ya coordenadas de textura o no
- En material hemos guardado el nombre de la ruta de su textura
- En renderer hemos declarado un mapa con clave la ruta de la textura y el valor esta para almacenarlas y asi poder recorrerar
- En modoVisualizacion tenemos alambre, solido y ahora textura
- Hemos creado los shaders correpondientes a la practica añadiendo las coordenadas de texturas en el apartado de la interfaz, un sampler2D y una segunda subrutina que dejará seleccionar el color base ya sea de textura o material
- ShaderProgram admite varios uniforms de subrutinas con 3 parametros
- En WindowType tenemos los botones para cargar, asignar las texturas y su propia ventana
- Apartado extra: definimos un skybox con su clase, shaders propios y la clase para su ventana

## Carga de la imagen

`Textura::cargar` decodifica el PNG con `lodepng::decode`, devolviendo los píxeles en RGBA de 8 bits. En PNG
se guarda la primera fila arriba, mientras que OpenGL espera el origen de las coordenadas de textura abajo, así que usamos el metodo para darle la vuelta antes de subirla a la GPU. 

La decodificación se hace antes de llegar a opengl: si el fichero no existe o está corrupto, se lanza una excepción y no queda ningún recurso a medias.


## Coordenadas de textura en los modelos

`Model` lee `mTextureCoords[0]` de cada malla de Assimp y las guarda en un VBO nuevo (atributo 2, dos `float`) junto a
las posiciones y las normales.

- Si una malla **no trae coordenadas**, se rellenan con (0, 0) para que los tres VBO tengan el mismo número de
  vértices. El modelo lo recuerda en `_tieneCoordTex`.
- `aiProcess_JoinIdenticalVertices` solo une los vértices que son idénticos en **todos** sus atributos, así que no
  borra las costuras de la textura.
- El triángulo de prueba lleva coordenadas (0, 0), (1, 0) y (0.5, 1).
- Los VBO se liberan en `liberar()` y se recrean en cada carga, como el resto de buffers.

## Shaders y subrutinas

`pag09-fs.glsl` tiene **dos uniforms de subrutina**, cada uno con su tipo:

1. `uniformEleccionColor` (tipo `fElegirColor`): elige el color base del fragmento.

2. `uMetodoColorElegido` (tipo `fCalcularColor(vec4 colorDePartida)`): elige el calculo de iluminacion


## Integración con el material y el renderer

- `Material` guarda solo el **nombre de la textura**, no el objeto. Así sigue siendo copiable por valor para que varios modelos pueden compartir la misma textura.
- `Renderer` es el único propietario de las texturas y las libera en `liberarRecursos`.
- `cargaTextura(ruta)` no vuelve a cargar una textura que ya está en la biblioteca. `asignaTextura(indice, ruta)` lanza
  `std::invalid_argument` si la ruta no está cargada y quita la textura si la ruta es la cadena vacía. Parte del
  material actual del modelo para no perder el resto de sus propiedades.
- Se dibuja la textura solo si el modo es `Textura`, el modelo tiene
  coordenadas de textura y su material tiene una textura cargada. En cualquier otro caso se dibuja con su material,
  sin error.
- En `dibujaModelos`, para cada modelo, se activa la textura, se envían `uTextura` y `uTexturado` y se elige
  `colorTextura` o `colorMaterial` con `activarSubrutina`, seguido de `aplicarSubrutinas`.
- La subrutina de la luz se elige en `aplicaLuz` con el mismo mecanismo (`elegirCalculoColor`), así que el cálculo de
  iluminación y el color base son decisiones independientes.


## Decisiones de diseño

- **Biblioteca de texturas en el `Renderer`**, usamos claves como rutas ya que cada textura es unica, se carga una vez aunque  no se use
- **El material guarda un nombre, no un puntero:** no hay punteros colgantes si se elimina una textura ni dueños
  compartidos que gestionar.
- **Dos subrutinas independientes** (color base e iluminación), tal como sugiere el apéndice del guion: añadir un
  nuevo origen de color no obliga a duplicar los cuatro tipos de luz.
- **Sin error si falta algo para texturizar:** un modelo sin coordenadas o sin textura asignada se dibuja con su
  material, de modo que cambiar al modo `Textura` nunca rompe la escena.
- **Fuerte garantía de excepciones** en la carga: primero se decodifica la imagen y solo después se crean los objetos
  OpenGL.

### Limitaciones

- Solo se cargan imágenes PNG (LodePNG).
- Cada modelo usa **una sola textura**, aunque tenga varias mallas. La textura se aplica por modelo, no por malla.
- La textura sustituye al color del material (`Kd` y `Ka`) pero no se mezcla con él.


## Apartados extra

### 1. Skybox con cube mapping

Definimos el skybox que es un cubo que envuelve toda la escena con su propio shader y su textura formada por 6 imagenes para completar el cubo. 

- **`Skybox`** posee los recursos de la GPU (VAO y VBO del cubo, y la textura `GL_TEXTURE_CUBE_MAP`) 
- El metodo para cargar el skybox lee seis ficheros `right`, `left`, `top`, `bottom`, `front` y `back` de
  `textures/skybox`, en el orden de las constantes de OpenGL (`GL_TEXTURE_CUBE_MAP_POSITIVE_X + i`: +X, -X, +Y, -Y,
  +Z, -Z). Las seis deben tener el mismo tamaño. Primero se decodifican todas las imágenes y se carga el shader, y
  solo después se crean los objetos OpenGL, de modo que si algo falla no queda nada a medias y se lanza una
  excepción. 
  -En este caso no tenemos que darle la vuelta a la textura ya que tiene el origen arriba.
- el vertex shader escribe `gl_Position = pos.xyww`. Tras la división por `w`, `z/w` vale 1:
  el cielo queda siempre en el plano más lejano.
- **Sin traslación:** a la matriz de vista se le quita la traslación (`mat4(mat3(vista))`), para que el cielo no se
  acerque ni se aleje cuando la cámara se mueve: solo gira con ella.
- Se dibuja el ultimo ya que al estar en z=1  no necesita calcular que hay delante.
- Usamos el blending aditivo, y el cielo se sumaría al fondo en lugar de sustituirlo. `dibujaSkybox` lo desactiva mientras dibuja y lo vuelve a activar después. Después deja activo el shader de los modelos.
-Definimos entornowindow para dibujar la casilla del skybox 
  `WindowType::Skybox` (un `int`). La primera vez que se activa se cargan las seis caras; si falla (falta un fichero),
  el error aparece en la ventana de mensajes y la casilla se desmarca. En modo alambre no se dibuja.

## Diagrama de clases
![alt text](UML-P9.png)