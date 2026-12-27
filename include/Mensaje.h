/**
 * @file Mensaje.h
 * @brief Definición de la clase Mensaje y enumeraciones para el protocolo de red.
 */

#ifndef MENSAJE_H
#define MENSAJE_H

#include <string>
#include <string.h>
#include <vector>

/**
 * @enum TipoTrama
 * @brief Identifica la naturaleza de la trama enviada por el socket.
 */
enum class TipoTrama {
    LOGIN,     /**< Petición de autenticación */
    TEXTO,     /**< Mensaje de chat estándar */
    COMANDO,   /**< Comando de administración (ej. /online, /logs) */
    RESPUESTA, /**< Respuesta del servidor a un cliente */
    ERROR      /**< Notificación de fallo o permisos insuficientes */
};

/**
 * @class Mensaje
 * @brief Encapsula la información transmitida en la red corporativa.
 * 
 * Gestiona el empaquetado (serialización) y desempaquetado (deserialización)
 * de los datos para su transmisión a través de sockets TCP.
 */
class Mensaje {
private:
    TipoTrama tipo;             /**< Clasificación de la trama */
    std::string remitente;      /**< ID del empleado que envía */
    std::string destinatario;   /**< ID del empleado destino o sistema */
    std::string payload;        /**< Contenido del mensaje (cifrado o plano) */
    std::string tiempo_envio;   /**< Marca de tiempo local del remitente */

public:
    /**
     * @brief Constructor principal del Mensaje.
     * @param t Tipo de la trama.
     * @param rem Identificador del remitente.
     * @param dest Identificador del destinatario.
     * @param msj Cuerpo del mensaje.
     * @param tiempo Hora formateada de envío.
     */
    Mensaje(TipoTrama t, std::string rem, std::string dest, std::string msj, std::string tiempo);

    /** @brief Obtiene el tipo de trama. */
    TipoTrama getTipo() const;
    /** @brief Obtiene el remitente del mensaje. */
    std::string getRemitente() const;
    /** @brief Obtiene el destinatario del mensaje. */
    std::string getDestinatario() const;
    /** @brief Obtiene el contenido del mensaje. */
    std::string getPayload() const;
    /** @brief Obtiene la marca de tiempo. */
    std::string getTiempoEnvio() const;
    
    /**
     * @brief Convierte el objeto en una cadena de texto delimitada por '|'.
     * @return Cadena serializada lista para la red.
     */
    std::string serializar() const;

    /**
     * @brief Reconstruye un objeto Mensaje desde una cadena serializada.
     * @param trama Cadena recibida por el socket.
     * @return Objeto Mensaje instanciado.
     */
    static Mensaje deserializar(const std::string& trama);
};

#endif
