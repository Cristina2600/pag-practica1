#include <exception>
#include <imgui.h>

#include "EntornoWindow.h"
#include "GUI.h"

namespace PAG
{
    void EntornoWindow::addListener (Listener* listener)
    {
        _listeners.push_back(listener);
    }

    void EntornoWindow::dibujarContenido ()
    {
        if (ImGui::Checkbox("Skybox", &_skybox))
        {
            notificarSkybox();
        }
    }

    void EntornoWindow::notificarSkybox ()
    {
        try
        {
            for (Listener* l : _listeners)
            {
                l->wakeUp(WindowType::Skybox, _skybox ? 1 : 0);
            }
        }
        catch (const std::exception& e)
        {
            _skybox = false;   // no se pudo activar: la casilla vuelve a su sitio
            GUI::getInstancia().aniadirMensaje(e.what());
        }
    }
}