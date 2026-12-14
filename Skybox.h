#ifndef SKYBOX_H
#define SKYBOX_H

#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "ShaderProgram.h"

namespace PAG
{
    //vamos a definir, un cubo que recubra la escena, un cube map y su shader propio
    //como trabaja con la gpu, no usa copia
    class Skybox
    {
        private:
            //tiene los valores tipicos para definir sus atributos
            GLuint _idVAO = 0;
            GLuint _idVBO = 0;
            GLuint _idCubemap = 0;
            ShaderProgram _shader;   // el skybox NO usa el shader de los modelos

        public:
            static constexpr GLuint UNIDAD = 1;   // unidad de textura del cubemap (la 0 es para texturas 2D)

            Skybox () = default;
            ~Skybox ();
            Skybox (const Skybox&) = delete;
            Skybox& operator= (const Skybox&) = delete;

            void cargar (const std::string& carpeta);  
            void dibujar (const glm::mat4& vista, const glm::mat4& proyeccion) const;
            void activarTextura () const;
            bool estaCargado () const;
            void liberar ();
    };
}

#endif