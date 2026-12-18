//clase que encapsula la geometria de UN modelo: su VAO, sus buffers y su transformacion de modelado
//clase para manejar los modelos, su geometria, vao, buffers y transformaciones necesarias

#ifndef MODEL_H
#define MODEL_H

#include <string>
#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "Material.h"

namespace PAG
{
    /**
     * @brief todas las transformacion de modelado 
     *        La rotacion se expresa en GRADOS (uno por eje).
     */
    struct Transformacion
    {
        glm::vec3 posicion = glm::vec3(0.0f); //traslacion
        glm::vec3 rotacion = glm::vec3(0.0f); //rotacion
        glm::vec3 escala   = glm::vec3(1.0f); //escalado
    };

    /**
     * @brief Un modelo 3D necesita su geometria formada por VAO, VBO e IBO y su matriz de modelado.
     *
     */
    class Model
    {
        private:
            GLuint idVAO = 0;       // similar al manual de instrucciones que buffers usar y como leerlos
            GLuint idVBOPos = 0;    // datos: posiciones (location 0)
            GLuint idVBOColor = 0;  // datos: colores (location 1)
            GLuint idIBO = 0;       // indices de los triangulos
            GLsizei _numIndices = 0;
            GLuint idVBONormal = 0;  // datos: normales (location 1)
            //coordenadas de las texturas 
            GLuint idVBOCoordTex = 0;
            //manejamos las uv de la malla
            bool _tieneCoordTex = false;

            std::string _nombre = "Modelo";
            Transformacion _transformacion;
            glm::mat4 _modelado = glm::mat4(1.0f);
            

            void crearBuffers (const std::vector<GLfloat>& posiciones,
                               const std::vector<GLfloat>& normales,
                               const std::vector<GLfloat>& coordTex,
                               const std::vector<GLfloat>& tangentes,
                               const std::vector<GLfloat>& bitangentes,
                               const std::vector<GLuint>& indices
                                ); //estos son los buffers que definen toda la geometria

            void actualizarMatrizModelado (); //funcion auxiliar en privado

            //cada modelo va a tener guardado su material
            Material _material;

            //atributos para definir tangentes y bitangentes
            GLuint idVBOTangente = 0;     
            GLuint idVBOBitangente = 0;   
            bool _tieneTangentes = false; // tenemos que verificar si hay tangentes de assimp

        public:
            Model () = default;
            ~Model ();

            // Posee recursos de la GPU: copiar daria dos objetos con los mismos identificadores
            Model (const Model&) = delete;
            Model& operator= (const Model&) = delete;

            /// Crea el triangulo con gradiente de la práctica anterior
            void crearTriangulo ();

            /**
             * Lee la ruta del fichero .obj para poder crear nuestro modelo 
             * @throw std::runtime_error si no se puede leer o no tiene triangulos
             */
            void cargarOBJ (const std::string& ruta);

            void dibujar () const;
            void liberar ();

            const glm::mat4& getMatrizModelado () const;
            const Transformacion& getTransformacion () const;
            void setTransformacion (const Transformacion& t);

            const std::string& getNombre () const;
            void setNombre (const std::string& nombre);

            const Material& getMaterial () const;
            void setMaterial (const Material& m);

            bool tieneCoordenadasTextura () const { return _tieneCoordTex; }
            bool tieneTangentes () const { return _tieneTangentes; }
    };
}

#endif //MODEL_H