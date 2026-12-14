#version 410

in vec3 direccion;
out vec4 colorFragmento;
uniform samplerCube uSkybox;

void main ()
{
    colorFragmento = vec4 ( texture ( uSkybox, direccion ).rgb, 1.0 );
}