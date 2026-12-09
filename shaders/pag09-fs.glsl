#version 410

// Bloque de interfaz de entrada: mismo nombre de bloque que en el vertex shader
in SalidaVS
{
    vec3 posicionVision;
    vec3 normalVision;
    vec2 coordTex;
} entrada;

out vec4 colorFragmento;

//Material del modelo 
uniform vec3  uKa;   // reflexion ambiente
uniform vec3  uKd;   // reflexion difusa
uniform vec3  uKs;   // reflexion especular
uniform float uNs;   // exponente especular

// atenuación de la luz
uniform float uKc;             // atenuacion: coeficiente constante
uniform float uKl;             // atenuacion: coeficiente lineal
uniform float uKq;             // atenuacion: coeficiente cuadratico

// Luz que se esta procesando en esta pasada (para la multipasada) 
uniform vec3  uIa;
uniform vec3  uId;
uniform vec3  uIs;
uniform vec3  uPosicionLuz;
uniform vec3  uDireccionLuz;   // desde la fuente hacia la escena, normalizada
uniform float uCosGamma;       // coseno de la semiapertura del foco
uniform float uS;              // exponente de bordes suaves del foco

uniform vec3  uColorAlambre;

//texturas
uniform sampler2D uTextura;
uniform bool      uTexturado;   // true si el color de partida viene de la textura

// Subrutina para el color de inicio
subroutine vec4 fElegirColor ();
subroutine uniform fElegirColor uniformEleccionColor;

// Subrutina para el color con luz, sin y el alambre
subroutine vec3 fCalcularColor ( vec4 colorDePartida );
subroutine uniform fCalcularColor uMetodoColorElegido;

subroutine ( fElegirColor )
vec4 colorTextura ()
{
    return texture ( uTextura, entrada.coordTex );
}

subroutine ( fElegirColor )
vec4 colorMaterial ()
{
    return vec4 ( uKd, 1.0 );
}

// Con textura, el color de la textura sustituye tambien a Ka
vec3 colorAmbiente ( vec4 colorDePartida )
{
    return uTexturado ? colorDePartida.rgb : uKa;
}

// Normal unitaria orientada hacia el observador
// cara trasera, no se ve la normal
vec3 normalVisible ()
{
    vec3 n = normalize ( entrada.normalVision );
    return gl_FrontFacing ? n : -n;
}

// Reflexion difusa + especular para la direccion
// kd es el color difuso de partida: el del material o el de la textura.
vec3 difusaYEspecular ( vec3 l, vec3 n, vec3 v, vec3 kd )
{
    vec3 r = reflect ( -l, n );
    vec3 difusa    = uId * kd * max ( dot ( l, n ), 0.0 );
    vec3 especular = uIs * uKs * pow ( max ( dot ( r, v ), 0.0 ), uNs );
    return difusa + especular;
}

// Factor de atenuacion con la distancia d a la luz
float atenuacion ( float d )
{
    return 1.0 / max ( uKc + uKl * d + uKq * d * d, 0.0001 );
}

subroutine ( fCalcularColor )
vec3 colorAlambre ( vec4 colorDePartida )
{
    return uColorAlambre;
}

subroutine ( fCalcularColor )
vec3 sinLuz ( vec4 colorDePartida )
{
    return vec3 ( 0.0 );
}

//subrutinas por cada una de las luces

subroutine ( fCalcularColor )
vec3 luzAmbiente ( vec4 colorDePartida )
{
    return uIa * colorAmbiente ( colorDePartida );
}

subroutine ( fCalcularColor )
vec3 luzPuntual ( vec4 colorDePartida )
{
    vec3 n = normalVisible ();
    vec3 v = normalize ( -entrada.posicionVision );
    vec3 haciaLuz = uPosicionLuz - entrada.posicionVision;
    float d = length ( haciaLuz );
    vec3 l = normalize ( haciaLuz );
    return atenuacion ( d ) * difusaYEspecular ( l, n, v, colorDePartida.rgb );
}

subroutine ( fCalcularColor )
vec3 luzDireccional ( vec4 colorDePartida )
{
    vec3 n = normalVisible ();
    vec3 v = normalize ( -entrada.posicionVision );
    vec3 l = -uDireccionLuz;
    return difusaYEspecular ( l, n, v, colorDePartida.rgb );
}

subroutine ( fCalcularColor )
vec3 luzFoco ( vec4 colorDePartida )
{
    vec3 n = normalVisible ();
    vec3 v = normalize ( -entrada.posicionVision );
    vec3 haciaLuz = uPosicionLuz - entrada.posicionVision;
    float d = length ( haciaLuz );
    vec3 l = normalize ( haciaLuz );

    float cosAlfa = dot ( -l, uDireccionLuz );
    if ( cosAlfa < uCosGamma )
    {
        return vec3 ( 0.0 );          // fuera del cono
    }
    float factor = pow ( max ( cosAlfa, 0.0 ), uS );   // bordes suaves
    return atenuacion ( d ) * factor * difusaYEspecular ( l, n, v, colorDePartida.rgb );
}

void main ()
{
    vec4 colorBase = uniformEleccionColor ();                       // 1) textura o material
    colorFragmento = vec4 ( uMetodoColorElegido ( colorBase ), 1.0 ); // 2) iluminarlo
}