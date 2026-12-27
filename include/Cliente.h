/**
 * @file Cliente.h
 * @brief Definición de la clase Cliente para la terminal empresarial.
 */

#ifndef CLIENTE_H
#define CLIENTE_H

#include <string>
#include <thread>
#include "Mensaje.h"

/**
 * @class Cliente
 * @brief Gestiona la conexión de red, la interfaz de usuario y el cifrado local.
 */
class Cliente {
private:
    std::string nombre_departamento; /**< Nombre del departamento asignado (legado/referencia) */
    int socket_fd;                   /**< Descriptor de archivo del socket TCP */
    
    /**
     * @brief Tarea concurrente para recibir datos de la red sin bloquear la consola.
     */
    void escucharMensajes(); 

public:
    /**
     * @brief Constructor del Cliente.
     * @param nombre Etiqueta inicial de la terminal.
     */
    Cliente(std::string nombre);
    
    /**
     * @brief Establece conexión TCP con el orquestador.
     * @param ip Dirección IPv4 del servidor.
     * @param puerto Puerto de escucha del servidor.
     * @return true si la conexión es exitosa, false en caso contrario.
     */
    bool conectarServidor(std::string ip, int puerto);
    
    /**
     * @brief Arranca el ciclo interactivo de autenticación y mensajería.
     */
    void iniciarChat();
    
    /**
     * @brief Aplica un algoritmo simétrico (ROT13) para proteger el mensaje en tránsito.
     * @param texto_plano El mensaje legible escrito por el usuario.
     * @return El mensaje ofuscado listo para ser enviado.
     */
    std::string cifrarMensaje(const std::string& texto_plano);
};

#endif // CLIENTE_H
