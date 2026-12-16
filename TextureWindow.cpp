#include <exception>
#include <filesystem>

#include <imgui.h>

#include "TextureWindow.h"
#include "GUI.h"
#include "Renderer.h"

namespace PAG
{
    TextureWindow::TextureWindow ()
    {
        _selector.SetTitle("Selecciona una textura PNG");
        _selector.SetTypeFilters({ ".png" });   //buscamos solo los .png
        if (std::filesystem::exists("textures"))
        {
            _selector.SetPwd("textures");
        }
    }

    void TextureWindow::addListener (Listener* listener)
    {
        _listeners.push_back(listener);
    }

    void TextureWindow::dibujarContenido ()
    {
        Renderer& r = Renderer::getInstancia();

        // boton para cargar
        if (ImGui::Button("Cargar PNG..."))
        {
            _selector.Open();
        }

        //todas las texturas que ya estan
        const int nTex = r.numTexturas();
        ImGui::Text("Texturas cargadas: %d", nTex);
        for (int i = 0; i < nTex; ++i)
        {
            ImGui::BulletText("%s", r.nombreTextura(i).c_str());
        }

        // le damos la textura al modelo
        const int nMod = r.numModelos();
        if (nMod == 0)
        {
            ImGui::TextUnformatted("No hay modelos en escena");
            return;
        }
        if (_modeloElegido >= nMod) _modeloElegido = nMod - 1;   //movemos los indices de los modelos si se borran

        // combo de modelos
        const std::string actual = r.nombreModelo(_modeloElegido);
        if (ImGui::BeginCombo("Modelo", actual.c_str()))
        {
            for (int i = 0; i < nMod; ++i)
            {
                const std::string etiqueta = r.nombreModelo(i) + "##tm" + std::to_string(i);
                if (ImGui::Selectable(etiqueta.c_str(), _modeloElegido == i))
                {
                    _modeloElegido = i;
                }
            }
            ImGui::EndCombo();
        }

        //esto es por si el modelo no tiene coordenadas de textura
        if (!r.modeloTieneUV(_modeloElegido))
        {
            ImGui::TextWrapped("Este modelo no tiene coordenadas de textura: "
                               "se dibujara con su material aunque tenga textura asignada.");
        }

        // combo de texturas: la posicion 0 es "(ninguna)"
        const std::string asignada = r.texturaAsignada(_modeloElegido);   
        const std::string vista = asignada.empty() ? "(ninguna)" : asignada;
        if (ImGui::BeginCombo("Textura", vista.c_str()))
        {
            if (ImGui::Selectable("(ninguna)", asignada.empty()))
            {
                notificarAsignacion(_modeloElegido, "");
            }
            for (int i = 0; i < nTex; ++i)
            {
                const std::string nombre = r.nombreTextura(i);
                const std::string etiqueta = nombre + "##tx" + std::to_string(i);
                if (ImGui::Selectable(etiqueta.c_str(), nombre == asignada))
                {
                    notificarAsignacion(_modeloElegido, nombre);
                }
            }
            ImGui::EndCombo();
        }
        // combo del mapa de normales : la posicion 0 es "(ninguno)"
        const std::string asignadaN = r.mapaNormalesAsignado(_modeloElegido); //guardamos la asignada
        const std::string vistaN = asignadaN.empty() ? "(ninguno)" : asignadaN;
        if (ImGui::BeginCombo("Mapa de normales", vistaN.c_str()))
        {
            if (ImGui::Selectable("(ninguno)##nm", asignadaN.empty()))
            {
                notificarNormales(_modeloElegido, ""); //si no hay mapa de normales asignada
            }
            for (int i = 0; i < nTex; ++i)
            {
                const std::string nombre = r.nombreTextura(i);
                const std::string etiqueta = nombre + "##nm" + std::to_string(i);
                if (ImGui::Selectable(etiqueta.c_str(), nombre == asignadaN))
                {
                    notificarNormales(_modeloElegido, nombre);
                }
            }
            ImGui::EndCombo();
        }
    }

    //se usa display() una vez por fotograma
    void TextureWindow::dibujarSelector ()
    {
        _selector.Display();
        if (_selector.HasSelected())
        {
            const std::string ruta = _selector.GetSelected().string();
            _selector.ClearSelected();
            notificarCarga(ruta);
        }
    }


    /**
     * notificaciones del renderer, es un punto de control ya que se capturan aqui para la ventana de mensajes
     */
    void TextureWindow::notificarCarga (const std::string& ruta)
    {
        try
        {
            for (Listener* l : _listeners)
            {
                l->wakeUp(WindowType::TextureLoad, ruta.c_str());
            }
            GUI::getInstancia().aniadirMensaje("Textura cargada: " + ruta);
        }
        catch (const std::exception& e)
        {
            GUI::getInstancia().aniadirMensaje(e.what());
        }
    }

    void TextureWindow::notificarAsignacion (int indice, const std::string& ruta)
    {
        try
        {
            for (Listener* l : _listeners)
            {
                l->wakeUp(WindowType::TextureAssign, indice, ruta.c_str());
            }
        }
        catch (const std::exception& e)
        {
            GUI::getInstancia().aniadirMensaje(e.what());
        }
    }
//metodo simple para notificar los cambios en las normales 
        void TextureWindow::notificarNormales (int indice, const std::string& ruta)
    {
        try
        {
            for (Listener* l : _listeners)
            {
                l->wakeUp(WindowType::NormalMapAssign, indice, ruta.c_str());
            }
        }
        catch (const std::exception& e)
        {
            GUI::getInstancia().aniadirMensaje(e.what());
        }
    }
}