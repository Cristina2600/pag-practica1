#include "Textura.h"

#include <cstring>      // std::memcpy ¿?
#include <stdexcept>
#include <utility>      // std::exchange ¿?
#include <vector>

#include "lodepng.h"

namespace
{
    /**
     * Da la vuelta vertical a una imagen.
     */
    void voltearVerticalmente (std::vector<unsigned char>& imagen,
                               unsigned ancho, unsigned alto)
    {
        const std::size_t bytesPorFila = static_cast<std::size_t>(ancho) * 4;  // RGBA
        std::vector<unsigned char> temporal(bytesPorFila);

        for (unsigned i = 0; i < alto / 2; ++i)
        {
            unsigned char* arriba = imagen.data() + i * bytesPorFila;
            unsigned char* abajo  = imagen.data() + (alto - i - 1) * bytesPorFila;

            std::memcpy(temporal.data(), arriba, bytesPorFila);
            std::memcpy(arriba, abajo, bytesPorFila);
            std::memcpy(abajo, temporal.data(), bytesPorFila);
        }
    }
}

namespace PAG
{
    Textura::~Textura ()
    {
        liberar();
    }

    // Para cambiar las texturas tendremos el id y lo movemos 
    Textura::Textura (Textura&& otra) noexcept
        : _id(std::exchange(otra._id, 0)),
          _ancho(std::exchange(otra._ancho, 0)),
          _alto(std::exchange(otra._alto, 0)),
          _ruta(std::move(otra._ruta))
    {
    }

    Textura& Textura::operator= (Textura&& otra) noexcept
    {
        if (this != &otra)
        {
            liberar();                               
            _id    = std::exchange(otra._id, 0);
            _ancho = std::exchange(otra._ancho, 0);
            _alto  = std::exchange(otra._alto, 0);
            _ruta  = std::move(otra._ruta);
        }
        return *this;
    }

    /**
     * Metodo para cargar el png que creará la textura completa con OpenGl, la decodifica por si hay fallos y solo se accede a la gpu si no hay fallos
     * Eso nos salva por si ya hay texturas creadas y cargadas, no se rompen
     */
    void Textura::cargar (const std::string& ruta)
    {
        // 1) Se decodifica primero leyendo la textura
        std::vector<unsigned char> imagen;
        unsigned ancho = 0, alto = 0;
        const unsigned error = lodepng::decode(imagen, ancho, alto, ruta);
        if (error)
        {
            throw std::runtime_error("No se pudo cargar la textura '" + ruta + "': "
                                     + lodepng_error_text(error));
        }

        // 2) esto se usa ya que el valor y=0 no está donde debería de estar
        voltearVerticalmente(imagen, ancho, alto);

        // 3)quitamos la textura anterior y ponemos la nueva
        liberar();

        glGenTextures(1, &_id);
        glBindTexture(GL_TEXTURE_2D, _id);

        // Parametros de aplicacion de la textura
        //GL_LINEAR ayuda cuando se expande o se reduce para que se interpolen texels (pixeles de la textura)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        //GL_CLAMP_TO_EDGE: las coordenadas fuera del rango repiten los ultimos texels 
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // Pasamos los pixeles a la GPU
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ancho, alto, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, imagen.data());

        glBindTexture(GL_TEXTURE_2D, 0);   // quitamos el enlace de la textura

        _ancho = ancho;
        _alto  = alto;
        _ruta  = ruta;
    }

    /**
     * Asociacion de la textura con la gpu, el sampler apunta a la unidad de la gpu
     */
    void Textura::activar (GLuint unidad) const
    {
        glActiveTexture(GL_TEXTURE0 + unidad);
        glBindTexture(GL_TEXTURE_2D, _id);
    }

    void Textura::liberar ()
    {
        if (_id != 0)
        {
            glDeleteTextures(1, &_id);
            _id = 0;
        }
        _ancho = 0;
        _alto  = 0;
        _ruta.clear();
    }
}