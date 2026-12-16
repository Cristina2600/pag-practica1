//esto es un enum con el que vamos a saber de donde viene cada notificacion

#ifndef WINDOWTYPE_H
#define WINDOWTYPE_H

namespace PAG
{
    /**
     * @brief Identifica que ventana/control de la interfaz ha generado
     *        una notificacion.
     */
    enum class WindowType
    {
        Background,  //Notificacion del selector de color de fondo
        ShaderProgram, //ahora podemos decidir que shader ejecutar
        CameraSelect,   // el usuario eligió un tipo de movimiento
        CameraMove,     // botón de dirección pulsado
        CameraZoom,     // slider del ángulo
        //atributos para poder tener varios modelos en la escena
        ModelLoad,     // ruta para los modelos
        ModelDelete,    // int indice
        //atributos para colocar distintos modelos en la rejilla
        ModelTransform,  // int indice + 9 double (posicion, rotacion, escala)
        ModelMaterial, // esto asignará el material de cada modelo
        RenderMode, //int para definir si es un alambre o es un sólido
        //vamos a cambiarle el color al alambre tambien
        WireColor,     // float* con el color rgb del alambre
        //luces de la escena
        LightAdd,      // int tipo (TipoLuz)
        LightRemove,   // int indice
        LightModify,  // int indice + const Luz* (la luz completa ya editada)
        //texturas
        TextureLoad,    // const char* ruta del PNG
        TextureAssign,  // int indice de modelo + const char* ruta ("" = ninguna)
        Skybox,
        ModelEnvironment,
        Shadows,
        NormalMapAssign
        };
}   

#endif //WINDOWTYPE_H