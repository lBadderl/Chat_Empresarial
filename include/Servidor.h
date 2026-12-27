/**
 * @file Servidor.h
 * @brief Definición del nodo central de la red corporativa.
 */

#ifndef SERVIDOR_H
#define SERVIDOR_H

#include <unordered_map>
#include <string>
#include <mutex>
#include <thread>
#include <fstream>
#include "../include/Mensaje.h"

/**
 * @struct Usuario
 * @brief Representa un registro de empleado en la base de datos de texto.
 */
struct Usuario {
    std::string id;             /**< Identificador único del empleado */
    std::string password;       /**< Contraseña de acceso */
    std::string nombre;         /**< Nombre de pila */
    std::string departamento;   /**< Departamento de adscripción */
    std::string rol;            /**< Nivel de privilegios (estandar o admin) */
};

/**
 * @class Servidor
 * @brief Orquesta las conexiones concurrentes, enruta mensajes y audita tráfico.
 */
class Servidor {
private:
    int server_fd;                                         /**< Socket maestro a la escucha */
    std::unordered_map<std::string, Usuario> db_usuarios;  /**< Base de datos en memoria */
    std::unordered_map<std::string, int> sesiones_activas; /**< Mapeo de ID Empleado a Socket TCP */
    
    std::mutex mtx_sesiones; /**< Protege la región crítica de sesiones concurrentes[cite: 1] */
    std::mutex mtx_log;      /**< Protege el acceso al archivo de auditoría[cite: 1] */
    std::mutex mtx_db;       /**< Protege la recarga en caliente de la base de datos[cite: 1] */
    std::ofstream archivo_log; /**< Flujo de salida para persistencia de logs[cite: 1] */

    /** @brief Lee el archivo txt y sincroniza la memoria (Hot-Reload). */
    void cargarUsuarios();
    /** @brief Sobrescribe el archivo txt con los datos en memoria. */
    void guardarUsuarios();
    
    /**
     * @brief Tarea ejecutada por cada hilo para gestionar un cliente específico.
     * @param client_socket Descriptor de conexión del usuario.
     */
    void manejarCliente(int client_socket);
    
    /**
     * @brief Guarda eventos y mensajes en el historial.
     * @param tipo Categoría del evento (SISTEMA, MENSAJE).
     * @param datos Contenido a auditar.
     */
    void registrarLog(const std::string& tipo, const std::string& datos);
    
    /** @brief Algoritmo inverso para descifrar logs cuando el CEO los solicita. */
    std::string aplicarCifradoSimetrico(const std::string& texto); 
    
    /** @brief Ejecuta órdenes privilegiadas de administración. */
    void procesarComando(const Mensaje& msj, int client_socket);

public:
    /**
     * @brief Inicializa el hardware de red y prepara estructuras de datos.
     * @param puerto Puerto TCP para recibir conexiones.
     */
    Servidor(int puerto);
    /** @brief Libera recursos, sockets y archivos abiertos. */
    ~Servidor();
    
    /** @brief Inicia el ciclo principal de aceptación de hilos. */
    void iniciar();
};

#endif
