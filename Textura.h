#pragma once

#include <string>
#include <glad/glad.h>  

namespace PAG
{
    /**
     * Cargamos las texturas desde los archivos png descargados
     *
     * Tendrá  guardado el id de la textura para marcarla y no se pasa por copia
     */
    class Textura
    {
        public:
            Textura () = default;
            ~Textura ();

            Textura (const Textura&) = delete; //desactivada la copia
            Textura& operator= (const Textura&) = delete;
            Textura (Textura&& otra) noexcept;
            Textura& operator= (Textura&& otra) noexcept;

            void cargar (const std::string& ruta);   //excepcion runtime_error
            void activar (GLuint unidad) const;      // asociamos el id a su textura
            void liberar ();

            bool estaCargada () const { return _id != 0; }
            GLuint getId () const { return _id; }
            unsigned getAncho () const { return _ancho; }
            unsigned getAlto () const { return _alto; }
            const std::string& getRuta () const { return _ruta; }

        private:
            GLuint      _id    = 0;   // empezamos sin textura 
            unsigned    _ancho = 0;
            unsigned    _alto  = 0;
            std::string _ruta;
    };
}