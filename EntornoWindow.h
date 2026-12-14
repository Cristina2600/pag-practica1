#ifndef ENTORNOWINDOW_H
#define ENTORNOWINDOW_H

#include <vector>
#include "Listener.h"

namespace PAG
{
    //controles para el skybox, notificara por si mismo al renderer
    class EntornoWindow
    {
        private:
            std::vector<Listener*> _listeners;
            bool _skybox = false;

            void notificarSkybox ();

        public:
            void addListener (Listener* listener);
            void dibujarContenido ();
    };
}

#endif