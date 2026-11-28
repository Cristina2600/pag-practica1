#version 410

// Bloque de interfaz de entrada: mismo nombre de bloque que en el vertex shader
in SalidaVS
{
    vec3 posicionVision;
    vec3 normalVision;
} entrada;

out vec4 colorFragmento;

// ---- Material del modelo ----
uniform vec3  uKa;   // reflexion ambiente
uniform vec3  uKd;   // reflexion difusa
uniform vec3  uKs;   // reflexion especular
uniform float uNs;   // exponente especular

// atenuación de la luz
uniform float uKc;             // atenuacion: coeficiente constante
uniform float uKl;             // atenuacion: coeficiente lineal
uniform float uKq;             // atenuacion: coeficiente cuadratico

// ---- Luz que se esta procesando en esta pasada (en espacio de vision) ----
uniform vec3  uIa;
uniform vec3  uId;
uniform vec3  uIs;
uniform vec3  uPosicionLuz;
uniform vec3  uDireccionLuz;   // desde la fuente hacia la escena, normalizada
uniform float uCosGamma;       // coseno de la semiapertura del foco
uniform float uS;              // exponente de bordes suaves del foco

uniform vec3  uColorAlambre;

// Tipo de la subrutina y uniform que representa la implementacion elegida
subroutine vec3 fCalcularColor ();
subroutine uniform fCalcularColor uMetodoColorElegido;

// Normal unitaria orientada hacia el observador: si el fragmento es de una
// cara trasera, se invierte (igual que en las diapositivas de bump mapping)
vec3 normalVisible ()
{
    vec3 n = normalize ( entrada.normalVision );
    return gl_FrontFacing ? n : -n;
}

// Reflexion difusa + especular para una direccion l hacia la luz,
// con la misma forma que las diapositivas
vec3 difusaYEspecular ( vec3 l, vec3 n, vec3 v )
{
    vec3 r = reflect ( -l, n );
    vec3 difusa    = uId * uKd * max ( dot ( l, n ), 0.0 );
    vec3 especular = uIs * uKs * pow ( max ( dot ( r, v ), 0.0 ), uNs );
    return difusa + especular;
}
// Factor de atenuacion con la distancia d a la luz
float atenuacion ( float d )
{
    return 1.0 / max ( uKc + uKl * d + uKq * d * d, 0.0001 );
}

subroutine ( fCalcularColor )
vec3 colorAlambre ()
{
    return uColorAlambre;
}

subroutine ( fCalcularColor )
vec3 sinLuz ()
{
    return vec3 ( 0.0 );
}

subroutine ( fCalcularColor )
vec3 luzAmbiente ()
{
    return uIa * uKa;
}

subroutine ( fCalcularColor )
vec3 luzPuntual ()
{
    vec3 n = normalVisible ();
    vec3 v = normalize ( -entrada.posicionVision );
    vec3 haciaLuz = uPosicionLuz - entrada.posicionVision;
    float d = length ( haciaLuz );
    vec3 l = normalize ( haciaLuz );
    return atenuacion ( d ) * difusaYEspecular ( l, n, v );
}

subroutine ( fCalcularColor )
vec3 luzDireccional ()
{
    vec3 n = normalVisible ();
    vec3 v = normalize ( -entrada.posicionVision );
    vec3 l = -uDireccionLuz;
    return difusaYEspecular ( l, n, v );
}

subroutine ( fCalcularColor )
vec3 luzFoco ()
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
    return atenuacion ( d ) * factor * difusaYEspecular ( l, n, v );
}

void main ()
{
    colorFragmento = vec4 ( uMetodoColorElegido (), 1.0 );
}