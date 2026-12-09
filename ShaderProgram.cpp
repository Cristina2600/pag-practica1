#include <fstream>
#include <sstream>
#include <stdexcept>
#include <glm/gtc/type_ptr.hpp>

#include "ShaderProgram.h"

namespace PAG
{
    ShaderProgram::~ShaderProgram ()
    {
        liberar();
    }

    std::string ShaderProgram::leerFichero (const std::string& ruta)
    {
        std::ifstream fichero (ruta);
        if (!fichero.is_open())
        {
            throw std::runtime_error("No se pudo abrir el fichero: " + ruta);
        }
        std::stringstream ss;
        ss << fichero.rdbuf();
        return ss.str();
    }

    GLuint ShaderProgram::compilarShader (GLenum tipo, const std::string& fuente,
                                          const std::string& etiqueta)
    {
        GLuint id = glCreateShader(tipo);
        const GLchar* texto = fuente.c_str();
        glShaderSource(id, 1, &texto, nullptr);
        glCompileShader(id);

        GLint resultado = GL_FALSE;
        glGetShaderiv(id, GL_COMPILE_STATUS, &resultado);
        if (resultado == GL_FALSE)
        {
            GLint longitud = 0;
            glGetShaderiv(id, GL_INFO_LOG_LENGTH, &longitud);
            std::string log(static_cast<size_t>(longitud), '\0');
            glGetShaderInfoLog(id, longitud, nullptr, &log[0]);

            glDeleteShader(id);
            throw std::runtime_error("Error al compilar el " + etiqueta + ":\n" + log);
        }
        return id;
    }

    void ShaderProgram::cargar (const std::string& nombreBase)
    {
        // Si ya habia un programa cargado (el usuario pulsa "Load" dos veces),
        // liberamos el anterior antes de crear uno nuevo
        liberar();

        std::string fuenteVS = leerFichero(nombreBase + "-vs.glsl");
        GLuint vs = compilarShader(GL_VERTEX_SHADER, fuenteVS, "vertex shader");

        GLuint fs = 0;
        try
        {
            std::string fuenteFS = leerFichero(nombreBase + "-fs.glsl");
            fs = compilarShader(GL_FRAGMENT_SHADER, fuenteFS, "fragment shader");
        }
        catch (...)
        {
            glDeleteShader(vs);
            throw;
        }

        GLuint sp = glCreateProgram();
        glAttachShader(sp, vs);
        glAttachShader(sp, fs);
        glLinkProgram(sp);

        GLint resultado = GL_FALSE;
        glGetProgramiv(sp, GL_LINK_STATUS, &resultado);
        if (resultado == GL_FALSE)
        {
            GLint longitud = 0;
            glGetProgramiv(sp, GL_INFO_LOG_LENGTH, &longitud);
            std::string log(static_cast<size_t>(longitud), '\0');
            glGetProgramInfoLog(sp, longitud, nullptr, &log[0]);

            glDeleteProgram(sp);
            glDeleteShader(vs);
            glDeleteShader(fs);
            throw std::runtime_error("Error al enlazar el shader program:\n" + log);
        }
        //tenemos que comprobar que haya algun uniform de subrutina
        GLint tam = 0;
        glGetProgramStageiv(sp, GL_FRAGMENT_SHADER, GL_ACTIVE_SUBROUTINE_UNIFORMS, &tam);
        _subrutinasFS.assign(static_cast<size_t>(tam), 0);

        idVS = vs;
        idFS = fs;
        idSP = sp;
    }

    void ShaderProgram::activar () const
    {
        glUseProgram(idSP);
    }

    GLint ShaderProgram::getUniformLocation (const std::string& nombre) const
    {
        return glGetUniformLocation(idSP, nombre.c_str());
    }

    bool ShaderProgram::estaCargado () const
    {
        return idSP != 0;
    }

        void ShaderProgram::liberar ()
    {
        if (idVS != 0) { glDeleteShader(idVS);  idVS = 0; }
        if (idFS != 0) { glDeleteShader(idFS);  idFS = 0; }
        if (idSP != 0) { glDeleteProgram(idSP); idSP = 0; }
        _subrutinasFS.clear();
        _ubicaciones.clear();
    }
    
        bool ShaderProgram::activarSubrutina (GLenum tipoShader, const std::string& nombreUniform,
                                          const std::string& nombreImplementacion)
    {
        if (tipoShader != GL_FRAGMENT_SHADER)
        {
            return false;   // aqui comprobamos que sea del fragment shader si o si
        }
        // id del indice del uniform
        const GLint posUniform = glGetSubroutineUniformLocation(idSP, tipoShader, nombreUniform.c_str());
        if (posUniform == -1)
        {
            return false;   // pag05 no tiene subrutinas: no es un error
        }
        // id del indice de la implementacion
        const GLuint indice = glGetSubroutineIndex(idSP, tipoShader, nombreImplementacion.c_str());
        if (indice == GL_INVALID_INDEX
            || static_cast<size_t>(posUniform) >= _subrutinasFS.size())
        {
            return false;
        }
        _subrutinasFS[static_cast<size_t>(posUniform)] = indice;
        return true;
    }

    void ShaderProgram::aplicarSubrutinas (GLenum tipoShader) const
    {
        if (tipoShader == GL_FRAGMENT_SHADER && !_subrutinasFS.empty())
        {
            glUniformSubroutinesuiv(tipoShader, static_cast<GLsizei>(_subrutinasFS.size()),
                                    _subrutinasFS.data());
        }
    }

    void ShaderProgram::setUniform (const std::string& nombre, int valor) const
    {
        const GLint loc = ubicacion(nombre);   // cambia por el nombre real de tu funcion
        if (loc != -1) { glUniform1i(loc, valor); }
    }

    void ShaderProgram::setUniform (const std::string& nombre, float v) const
    {
        glUniform1f(ubicacion(nombre), v);
    }

    void ShaderProgram::setUniform (const std::string& nombre, const glm::vec3& v) const
    {
        glUniform3fv(ubicacion(nombre), 1, glm::value_ptr(v));
    }

    void ShaderProgram::setUniform (const std::string& nombre, const glm::mat3& m) const
    {
        glUniformMatrix3fv(ubicacion(nombre), 1, GL_FALSE, glm::value_ptr(m));
    }

    void ShaderProgram::setUniform (const std::string& nombre, const glm::mat4& m) const
    {
        glUniformMatrix4fv(ubicacion(nombre), 1, GL_FALSE, glm::value_ptr(m));
    }
        /**
     * Ubicacion de un uniform, con cache: solo se pregunta a OpenGL la primera vez.
     * Se guarda tambien el -1 (uniform que el shader no tiene), y asi los shaders
     * antiguos como pag05 no repiten la consulta ni dan error.
     */
    GLint ShaderProgram::ubicacion (const std::string& nombre) const
    {
        const auto it = _ubicaciones.find(nombre);
        if (it != _ubicaciones.end())
        {
            return it->second;
        }
        const GLint loc = glGetUniformLocation(idSP, nombre.c_str());
        _ubicaciones[nombre] = loc;
        return loc;
    }
}