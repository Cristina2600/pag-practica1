#version 410

layout (location = 0) in vec3 posicion;

out vec3 direccion;

uniform mat4 matrizVista;        // vision SIN traslacion
uniform mat4 matrizProyeccion;

void main ()
{
    direccion = posicion;
    vec4 pos = matrizProyeccion * matrizVista * vec4 ( posicion, 1.0 );
    gl_Position = pos.xyww;   // z = w -> tras la division z/w = 1: siempre al fondo
}