#version 410

layout (location = 0) in vec3 posicion;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 coordTex;  //(coordenadas de la textura en formato (u,v))

uniform mat4 matrizMVP;      // proyeccion * vision * modelado
uniform mat4 matrizMV;       // vision * modelado
uniform mat3 matrizNormal;   // transpose(inverse(mat3(MV)))

// Bloque de interfaz de salida: agrupa lo que se envia al fragment shader
out SalidaVS
{
    vec3 posicionVision; //esto es en el espacio de vision
    vec3 normalVision;
    vec2 coordTex;  //coordenadas de tectura pero ya interpoladas
} salida;

void main ()
{
    salida.posicionVision = vec3 ( matrizMV * vec4 ( posicion, 1 ) );
    salida.normalVision   = normalize ( matrizNormal * normal );
    salida.coordTex       = coordTex;
    gl_Position           = matrizMVP * vec4 ( posicion, 1 );
}