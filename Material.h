#ifndef MATERIAL_H
#define MATERIAL_H

#include <string>
#include <glm/glm.hpp>

namespace PAG
{
    /**
     * @brief Propiedades de material de un modelo: colores ambiente, difuso y
     *        especular, exponente especular (brillo) y, opcionalmente, la textura.
     *        Solo contiene tipos por valor (la textura se guarda como un nombre, no
     *        como el recurso de GPU), asi que las operaciones de copia generadas por
     *        el compilador son correctas (regla del cero).
     */
    class Material
    {
        private:
            glm::vec3 _ambiente  = glm::vec3(0.2f);
            glm::vec3 _difuso    = glm::vec3(0.8f);
            glm::vec3 _especular = glm::vec3(1.0f);
            float _exponente     = 32.0f;
            std::string _textura;   // clave de la textura en la biblioteca del Renderer ("" = sin textura)
            std::string _texturaNormales; //esta es la ruta de las normales

        public:
            Material () = default;
            Material (const glm::vec3& ambiente, const glm::vec3& difuso,
                      const glm::vec3& especular, float exponente)
                : _ambiente(ambiente), _difuso(difuso),
                  _especular(especular), _exponente(exponente) {}

            const glm::vec3& getAmbiente () const  { return _ambiente; }
            const glm::vec3& getDifuso () const    { return _difuso; }
            const glm::vec3& getEspecular () const { return _especular; }
            float getExponente () const            { return _exponente; }

            void setAmbiente (const glm::vec3& c)  { _ambiente = c; }
            void setDifuso (const glm::vec3& c)    { _difuso = c; }
            void setEspecular (const glm::vec3& c) { _especular = c; }
            void setExponente (float e)            { _exponente = e; }

            // Textura: el Material solo guarda su nombre; el dueño es el Renderer
            const std::string& getTextura () const { return _textura; }
            void setTextura (const std::string& t) { _textura = t; }
            bool tieneTextura () const             { return !_textura.empty(); }

            //metodos para todas las normales 
            const std::string& getTexturaNormales () const { return _texturaNormales; }
            void setTexturaNormales (const std::string& ruta) { _texturaNormales = ruta; }
            bool tieneTexturaNormales () const { return !_texturaNormales.empty(); } //hay que verificar que ya existan las normales
    };
}

#endif //MATERIAL_H