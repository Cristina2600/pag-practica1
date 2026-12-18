#include <stdexcept>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <glm/gtc/matrix_transform.hpp>

#include "Model.h"
#include <algorithm>
namespace
{
    /**
     * Anade al final de los arrays los vertices e indices de UNA malla de Assimp.
     * Como todas las mallas acaban en un unico VAO, los indices de cada malla hay
     * que desplazarlos tantos vertices como ya hubiera.
     * tieneCoordTex y tieneTangentes se ponen a true (nunca a false) si esta malla
     * trae datos reales de ese tipo.
     */
    void procesarMalla (const aiMesh* malla,
                        std::vector<GLfloat>& posiciones,
                        std::vector<GLfloat>& normales,
                        std::vector<GLfloat>& coordTex,
                        std::vector<GLfloat>& tangentes,
                        std::vector<GLfloat>& bitangentes,
                        std::vector<GLuint>& indices,
                        bool& tieneCoordTex,
                        bool& tieneTangentes)
    {
        // cuantos vertices hay ya, para desplazar los indices de esta malla
        const GLuint desplazamiento = static_cast<GLuint>(posiciones.size() / 3);
        const bool tieneUV = malla->HasTextureCoords(0);   // primer juego de UV
        // Si hay tangentes, tambien hay bitangentes (Assimp las genera juntas)
        const bool tieneTg = malla->HasTangentsAndBitangents();

        if (tieneUV) { tieneCoordTex = true; }
        if (tieneTg) { tieneTangentes = true; }

        for (unsigned int v = 0; v < malla->mNumVertices; ++v)
        {
            const aiVector3D& p = malla->mVertices[v];
            posiciones.push_back(p.x);
            posiciones.push_back(p.y);
            posiciones.push_back(p.z);

            //aqui tenemos las normales
            if (malla->HasNormals())
            {
                const aiVector3D& n = malla->mNormals[v];
                normales.push_back(n.x);
                normales.push_back(n.y);
                normales.push_back(n.z);
            }
            else
            {
                normales.push_back(0.0f);
                normales.push_back(0.0f);
                normales.push_back(1.0f);
            }

            // estas son coordenadas de textura, con 2 floats por vertice
            if (tieneUV)
            {
                const aiVector3D& t = malla->mTextureCoords[0][v];
                coordTex.push_back(t.x);   // u
                coordTex.push_back(t.y);   // v
            }
            else
            {
                coordTex.push_back(0.0f);
                coordTex.push_back(0.0f);
            }

            // Tangente y bitangente, siempre 3 floats cada una por vertice
            if (tieneTg)
            {
                const aiVector3D& t = malla->mTangents[v];
                tangentes.push_back(t.x);
                tangentes.push_back(t.y);
                tangentes.push_back(t.z);

                const aiVector3D& b = malla->mBitangents[v];
                bitangentes.push_back(b.x);
                bitangentes.push_back(b.y);
                bitangentes.push_back(b.z);
            }
            else
            {
                tangentes.push_back(1.0f);  tangentes.push_back(0.0f);  tangentes.push_back(0.0f);
                bitangentes.push_back(0.0f); bitangentes.push_back(1.0f); bitangentes.push_back(0.0f);
            }
        }

        for (unsigned int f = 0; f < malla->mNumFaces; ++f)   // las caras de la malla
        {
            const aiFace& cara = malla->mFaces[f];
            if (cara.mNumIndices != 3)  // tras aiProcess_Triangulate solo deberian quedar triangulos
            {
                continue;
            }
            for (unsigned int j = 0; j < 3; ++j)
            {
                indices.push_back(cara.mIndices[j] + desplazamiento);
            }
        }
    }

        /**
     * Centra la malla en el origen y la escala para que quepa en una esfera del
     * diametro indicado. Asi todos los modelos ocupan un espacio comparable y
     * pueden repartirse en una cuadricula sin solaparse, vengan del OBJ que vengan.
     * Las normales no cambian: una escala uniforme no altera su direccion.
     */
    void normalizarTamano (std::vector<GLfloat>& posiciones, float diametro)
    {
        if (posiciones.size() < 3)
        {
            return;
        }

        glm::vec3 minimo(posiciones[0], posiciones[1], posiciones[2]);
        glm::vec3 maximo = minimo;
        for (size_t i = 0; i + 2 < posiciones.size(); i += 3)
        {
            const glm::vec3 p(posiciones[i], posiciones[i + 1], posiciones[i + 2]);
            minimo = glm::min(minimo, p);
            maximo = glm::max(maximo, p);
        }
        const glm::vec3 centro = (minimo + maximo) * 0.5f;

        float radio = 0.0f;   // distancia del centro al vertice mas lejano
        for (size_t i = 0; i + 2 < posiciones.size(); i += 3)
        {
            const glm::vec3 p(posiciones[i], posiciones[i + 1], posiciones[i + 2]);
            radio = std::max(radio, glm::length(p - centro));
        }
        if (radio <= 0.0f)
        {
            return;
        }

        const float factor = (diametro * 0.5f) / radio;
        for (size_t i = 0; i + 2 < posiciones.size(); i += 3)
        {
            posiciones[i]     = (posiciones[i]     - centro.x) * factor;
            posiciones[i + 1] = (posiciones[i + 1] - centro.y) * factor;
            posiciones[i + 2] = (posiciones[i + 2] - centro.z) * factor;
        }
    }

        /// Recorre el arbol de nodos de Assimp procesando las mallas de cada nodo
    void procesarNodo (const aiNode* nodo, const aiScene* escena,
                       std::vector<GLfloat>& posiciones,
                       std::vector<GLfloat>& normales,
                       std::vector<GLfloat>& coordTex,
                       std::vector<GLfloat>& tangentes,
                       std::vector<GLfloat>& bitangentes,
                       std::vector<GLuint>& indices,
                       bool& tieneCoordTex,
                       bool& tieneTangentes)
    {
        for (unsigned int i = 0; i < nodo->mNumMeshes; ++i)
        {
            procesarMalla(escena->mMeshes[nodo->mMeshes[i]], posiciones, normales, coordTex,
                          tangentes, bitangentes, indices, tieneCoordTex, tieneTangentes);
        }
        for (unsigned int i = 0; i < nodo->mNumChildren; ++i)
        {
            procesarNodo(nodo->mChildren[i], escena, posiciones, normales, coordTex,
                         tangentes, bitangentes, indices, tieneCoordTex, tieneTangentes);
        }
    }
    
}

namespace PAG
{
    Model::~Model ()
    {
        liberar();
    }

    /**
     * Crea el VAO con sus VBOs e IBO a partir de arrays en CPU.
     * El VAO se activa PRIMERO: todo lo que se configura despues queda grabado en el.
     */
       void Model::crearBuffers (const std::vector<GLfloat>& posiciones,
                              const std::vector<GLfloat>& normales,
                              const std::vector<GLfloat>& coordTex,
                              const std::vector<GLfloat>& tangentes,
                              const std::vector<GLfloat>& bitangentes,
                              const std::vector<GLuint>& indices)
    {
        liberar();  // por si el modelo ya tenia geometria

        _numIndices = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &idVAO);
        glBindVertexArray(idVAO);   // PRIMERO el VAO: todo lo siguiente queda grabado en el

        // Atributo 0: posiciones
        glGenBuffers(1, &idVBOPos);
        glBindBuffer(GL_ARRAY_BUFFER, idVBOPos);
        glBufferData(GL_ARRAY_BUFFER, posiciones.size() * sizeof(GLfloat), posiciones.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(0);

        // Atributo 1: normales
        glGenBuffers(1, &idVBONormal);
        glBindBuffer(GL_ARRAY_BUFFER, idVBONormal);
        glBufferData(GL_ARRAY_BUFFER, normales.size() * sizeof(GLfloat), normales.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(1);

        // Atributo 2: coordenadas de textura (u, v)
        glGenBuffers(1, &idVBOCoordTex);
        glBindBuffer(GL_ARRAY_BUFFER, idVBOCoordTex);
        glBufferData(GL_ARRAY_BUFFER, coordTex.size() * sizeof(GLfloat), coordTex.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(2);

        // Atributo 3: tangentes (P10)
        glGenBuffers(1, &idVBOTangente);
        glBindBuffer(GL_ARRAY_BUFFER, idVBOTangente);
        glBufferData(GL_ARRAY_BUFFER, tangentes.size() * sizeof(GLfloat), tangentes.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(3);

        // Atributo 4: bitangentes (P10)
        glGenBuffers(1, &idVBOBitangente);
        glBindBuffer(GL_ARRAY_BUFFER, idVBOBitangente);
        glBufferData(GL_ARRAY_BUFFER, bitangentes.size() * sizeof(GLfloat), bitangentes.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
        glEnableVertexAttribArray(4);

        // Indices (el VAO recuerda este IBO)
        glGenBuffers(1, &idIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

        glBindVertexArray(0);  // dejamos de modificar este VAO
    }

    //hay que añadir ahora las tangentes y bitangentes de las tangentes     
        void Model::crearTriangulo ()
    {
        std::vector<GLfloat> posiciones = { -.5f, -.5f, 0.0f,
                                             .5f, -.5f, 0.0f,
                                             .0f,  .5f, 0.0f };
        std::vector<GLfloat> normales   = { 0.0f, 0.0f, 1.0f,
                                            0.0f, 0.0f, 1.0f,
                                            0.0f, 0.0f, 1.0f };
        std::vector<GLfloat> coordTex   = { 0.0f, 0.0f,
                                            1.0f, 0.0f,
                                            0.5f, 1.0f };
        std::vector<GLfloat> tangentes  = { 1.0f, 0.0f, 0.0f,     // direccion del eje u
                                            1.0f, 0.0f, 0.0f,
                                            1.0f, 0.0f, 0.0f };
        std::vector<GLfloat> bitangentes = { 0.0f, 1.0f, 0.0f,    // direccion del eje v
                                             0.0f, 1.0f, 0.0f,
                                             0.0f, 1.0f, 0.0f };
        std::vector<GLuint> indices     = { 0, 1, 2 };

        crearBuffers(posiciones, normales, coordTex, tangentes, bitangentes, indices);
        _tieneCoordTex = true;      // despues de crearBuffers, que llama a liberar()
        _tieneTangentes = true;
    }

        void Model::cargarOBJ (const std::string& ruta)
    {
        Assimp::Importer importador;
        const aiScene* escena = importador.ReadFile(ruta,
            aiProcess_JoinIdenticalVertices
            | aiProcess_Triangulate
            | aiProcess_GenSmoothNormals
            | aiProcess_CalcTangentSpace);        

        if (escena == nullptr || (escena->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || escena->mRootNode == nullptr)
        {
            throw std::runtime_error("No se pudo cargar el modelo '" + ruta + "': " + importador.GetErrorString());
        }

        std::vector<GLfloat> posiciones;
        std::vector<GLfloat> normales;
        std::vector<GLfloat> coordTex;
        std::vector<GLfloat> tangentes;
        std::vector<GLfloat> bitangentes;
        std::vector<GLuint> indices;
        bool tieneCoordTex = false;
        bool tieneTangentes = false;
        procesarNodo(escena->mRootNode, escena, posiciones, normales, coordTex,
                     tangentes, bitangentes, indices, tieneCoordTex, tieneTangentes);

        if (indices.empty())
        {
            throw std::runtime_error("El modelo '" + ruta + "' no contiene triangulos");
        }
        // Todos los VBO tienen que describir los mismos vertices
        const size_t nVertices = posiciones.size() / 3;
        if (coordTex.size() / 2 != nVertices
            || tangentes.size() / 3 != nVertices
            || bitangentes.size() / 3 != nVertices)
        {
            throw std::logic_error("El modelo '" + ruta + "': los atributos de vertice "
                                   "no coinciden con el numero de vertices");
        }

        normalizarTamano(posiciones, 1.0f);
        crearBuffers(posiciones, normales, coordTex, tangentes, bitangentes, indices);
        _tieneCoordTex = tieneCoordTex;      // despues de crearBuffers, que llama a liberar()
        _tieneTangentes = tieneTangentes;
    }

    /**
     * Dibuja el modelo. El Renderer ya ha activado el shader program y ha
     * enviado el uniform con la matriz de este modelo.
     */
    void Model::dibujar () const
    {
        if (idVAO == 0)
        {
            return;
        }
        glBindVertexArray(idVAO);
        glDrawElements(GL_TRIANGLES, _numIndices, GL_UNSIGNED_INT, nullptr);
    }

    /// Borra primero el VAO y despues los buffers (el VAO no borra los buffers por si solo)
       void Model::liberar ()
    {
        if (idVAO != 0)           { glDeleteVertexArrays(1, &idVAO);       idVAO = 0; }
        if (idVBOPos != 0)        { glDeleteBuffers(1, &idVBOPos);         idVBOPos = 0; }
        if (idVBONormal != 0)     { glDeleteBuffers(1, &idVBONormal);      idVBONormal = 0; }
        if (idVBOCoordTex != 0)   { glDeleteBuffers(1, &idVBOCoordTex);    idVBOCoordTex = 0; }
        if (idVBOTangente != 0)   { glDeleteBuffers(1, &idVBOTangente);    idVBOTangente = 0; }
        if (idVBOBitangente != 0) { glDeleteBuffers(1, &idVBOBitangente);  idVBOBitangente = 0; }
        if (idIBO != 0)           { glDeleteBuffers(1, &idIBO);            idIBO = 0; }
        _numIndices = 0;
    }

    /**
     * M = T * Rx * Ry * Rz * S
     * Al aplicarse sobre un vertice, el orden real es: primero escala, despues
     * rotacion en Z, Y, X y por ultimo traslacion.
     */
    void Model::actualizarMatrizModelado ()
    {
        glm::mat4 m(1.0f);
        m = glm::translate(m, _transformacion.posicion);
        m = glm::rotate(m, glm::radians(_transformacion.rotacion.x), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::rotate(m, glm::radians(_transformacion.rotacion.y), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(_transformacion.rotacion.z), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::scale(m, _transformacion.escala);
        _modelado = m;
    }

    const glm::mat4& Model::getMatrizModelado () const
    {
        return _modelado;
    }

    const Transformacion& Model::getTransformacion () const
    {
        return _transformacion;
    }

    void Model::setTransformacion (const Transformacion& t)
    {
        _transformacion = t;
        actualizarMatrizModelado();
    }

    const std::string& Model::getNombre () const
    {
        return _nombre;
    }

    void Model::setNombre (const std::string& nombre)
    {
        _nombre = nombre;
    }

    const Material& Model::getMaterial () const { return _material; }

    void Model::setMaterial (const Material& m) { _material = m; }
}