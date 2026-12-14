//encapsulamos la funcionalidad de dear imgui para usar el patrón singleton

#ifndef GUI_H
#define GUI_H

#include <vector> //vamos a necesitar un vector dinámico para almacenar a todos los listeners
#include <string>
#include <stdexcept>
#include "CameraMovement.h"
#include "ModelWindow.h"
#include "TransformWindow.h"
#include "MaterialWindow.h"
#include "ModeloVisualizacion.h"
#include "LightWindow.h"
#include "TextureWindow.h"
#include "EntornoWindow.h"
struct GLFWwindow; //forward declaration, es solo para declarar la funcion inicializar más abajo

#include "Listener.h" //vamos a necesitar un vector de objetos que escuchen los cambios 

namespace PAG //vamos a usar siempre nuestro espacio de nombres
{
    /** @brief aqui vamos a tener toda la comunicacion Dear ImGui para el patron singleton
     * Ademas tendremos todos los objetos que cambian de estado y modifica a los que escuchan a traves de los listeners.
     * Toda la interfaz vive en un unico panel fijo con secciones desplegables.
     */

    class GUI
    {
        private:
            static GUI* instancia;  //puntero a si mismo, base del patron singleton

            std::vector<Listener*> _listeners;  // todos los observadores
            float _bgColorPicker[3];             // Color mostrado en el selector, esta es la variable que se modifica directamente mediante imgui
            std::vector<std::string> _mensajes;  // todos los mensajes para que se muestren en una ventanita

            GUI (); //el constructor es privado para que no se pueda instanciar desde ningun lado

            // Notifica a todos los observadores un cambio en el color de fondo
            void AvisarListenersCambioFondo ();
            std::string _nombreShader = "pag08";   // texto para poder manejar los shaders 
            //atributos privados para la cámara y sus movimientos
            int   _movimiento = static_cast<int>(CameraMovement::Orbit); // mismo valor por defecto que Renderer
            float _fovX = 60.0f;                                         // mismo valor por defecto que Camera
            void notificarMovimiento (double horizontal, double vertical);
            std::string _mensajePendiente;

            //contenido de cada ventana (se dibujan dentro del panel unico)
            ModelWindow _ventanaModelos;
            TransformWindow _ventanaTransformaciones;
            MaterialWindow _ventanaMaterial; 
            //para las luces
            LightWindow _ventanaLuces;
            //para las texturas
            TextureWindow _ventanaTexturas;
            EntornoWindow _ventanaEntorno;
            //el modo de visualizacion tendrá dos enteros, por defecto solido
            int _modoVisualizacion = static_cast<int>(ModoVisualizacion::Solido); 
            
            //cambiar colores del alambre
            float _colorAlambre[3] = { 1.0f, 0.0f, 0.0f };   // mismo valor por defecto que Renderer

            //una funcion por cada seccion desplegable del panel
            void dibujarSeccionFondo ();
            void dibujarSeccionShader ();
            void dibujarSeccionCamara ();
            void dibujarSeccionVisualizacion ();
            void dibujarSeccionMensajes ();

        public:
            virtual ~GUI (); //vamos a tener un destructor virtual por si luego hay clases hijas 
            static GUI& getInstancia (); //así es la única forma de acceder al objeto

            void inicializar (GLFWwindow* window);
            void dibujarControles ();
            void renderizar ();
            void liberar ();

            void anadirListener (Listener* listener); //metodo para que los objetos renderer se subscriban
            void aniadirMensaje (const std::string& mensaje);
            //cambiar color interfaz
            void aplicarEstiloMorado ();
            std::string recogerMensajePendiente ();
    };
}

#endif //GUI_H