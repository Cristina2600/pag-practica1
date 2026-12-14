#include <stdexcept>
#include <vector>
#include <filesystem>

#include "Skybox.h"
#include "lodepng.h"

namespace PAG
{
    Skybox::~Skybox () { liberar(); } //destructor con la funcion liberar

    bool Skybox::estaCargado () const { return _idCubemap != 0; } //verifica si está ya

    void Skybox::liberar ()
    {
        if (_idCubemap != 0) { glDeleteTextures(1, &_idCubemap);   _idCubemap = 0; }
        if (_idVBO != 0)     { glDeleteBuffers(1, &_idVBO);        _idVBO = 0; }
        if (_idVAO != 0)     { glDeleteVertexArrays(1, &_idVAO);   _idVAO = 0; }
    }
    //el orden en el que dibujamos las caras viene definido por opengl
    void Skybox::cargar (const std::string& carpeta)
    {
        static const char* NOMBRES[6] = { "right", "left", "top", "bottom", "front", "back" };

        //primero como con la textura, decodificamos la imagen, por si hay errores, el cube map si tiene el origen arriba, no hay que darle la vuelta
        std::vector<std::vector<unsigned char>> caras(6); //doble vector porque define ancho y alto
        unsigned ancho = 0, alto = 0;
        for (int i = 0; i < 6; ++i)
        {
            const std::string ruta = carpeta + "/" + NOMBRES[i] + ".png";
            unsigned w = 0, h = 0; //guardamos los valores que despues seran ancho y alto
            const unsigned error = lodepng::decode(caras[i], w, h, ruta);
            if (error != 0)
            {
                throw std::runtime_error("No se pudo cargar la cara del skybox '" + ruta + "': "
                                         + lodepng_error_text(error)
                                         + " | carpeta de trabajo: "
                                         + std::filesystem::current_path().string());
            }
            if (i == 0) { ancho = w; alto = h; }
            else if (w != ancho || h != alto)
            {
                throw std::runtime_error("Las 6 caras del skybox deben tener el mismo tamano");
            }
        }

        _shader.cargar("shaders/skybox");

        liberar();

        glGenTextures(1, &_idCubemap);
        glBindTexture(GL_TEXTURE_CUBE_MAP, _idCubemap);
        for (int i = 0; i < 6; ++i)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA,
                         static_cast<GLsizei>(ancho), static_cast<GLsizei>(alto), 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, caras[i].data());
        }
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        // Cubo de lado 2: su posicion sirve a la vez como DIRECCION para leer el cube map
        const GLfloat vertices[] = {
            -1,  1, -1,  -1, -1, -1,   1, -1, -1,    1, -1, -1,   1,  1, -1,  -1,  1, -1,
            -1, -1,  1,  -1, -1, -1,  -1,  1, -1,   -1,  1, -1,  -1,  1,  1,  -1, -1,  1,
             1, -1, -1,   1, -1,  1,   1,  1,  1,    1,  1,  1,   1,  1, -1,   1, -1, -1,
            -1, -1,  1,  -1,  1,  1,   1,  1,  1,    1,  1,  1,   1, -1,  1,  -1, -1,  1,
            -1,  1, -1,   1,  1, -1,   1,  1,  1,    1,  1,  1,  -1,  1,  1,  -1,  1, -1,
            -1, -1, -1,  -1, -1,  1,   1, -1, -1,    1, -1, -1,  -1, -1,  1,   1, -1,  1
        };

        glGenVertexArrays(1, &_idVAO);
        glBindVertexArray(_idVAO);
        glGenBuffers(1, &_idVBO);
        glBindBuffer(GL_ARRAY_BUFFER, _idVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void Skybox::activarTextura () const
    {
        glActiveTexture(GL_TEXTURE0 + UNIDAD);
        glBindTexture(GL_TEXTURE_CUBE_MAP, _idCubemap);
    }

    void Skybox::dibujar (const glm::mat4& vista, const glm::mat4& proyeccion) const
    {
        if (!estaCargado()) return;

        _shader.activar();
        // Sin traslacion ya que el cielo no se carca ni se aleja
        _shader.setUniform("matrizVista", glm::mat4(glm::mat3(vista)));
        _shader.setUniform("matrizProyeccion", proyeccion);
        _shader.setUniform("uSkybox", static_cast<int>(UNIDAD));

        activarTextura();
        glBindVertexArray(_idVAO);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
    }
}