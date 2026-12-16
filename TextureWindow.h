#ifndef TEXTUREWINDOW_H
#define TEXTUREWINDOW_H

#include <string>
#include <vector>

#include <imfilebrowser.h>

#include "Listener.h"

namespace PAG
{
    /**
     * @brief Todos los metodos de las texturas: cargar png y darselo a un modelo
     *        Sigue usando el patron observador por lo que solo notifica a renderer
     */
    class TextureWindow
    {
        private:
            std::vector<Listener*> _listeners;
            ImGui::FileBrowser _selector;   // para elegir el png que queremos
            int _modeloElegido = 0;         // modelo al que se asigna la textura

            void notificarCarga (const std::string& ruta);
            void notificarAsignacion (int indice, const std::string& ruta);

        public:
            TextureWindow ();
            void addListener (Listener* listener);
            void dibujarContenido ();   // dentro del panel
            void dibujarSelector ();    // ventana flotante, FUERA del panel
            void notificarNormales (int indice, const std::string& ruta); //metodo para llamar los mapas de normales 
    };
}

#endif //TEXTUREWINDOW_H