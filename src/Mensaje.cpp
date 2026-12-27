/**
 * @file Mensaje.cpp
 * @brief Implementación de los métodos de serialización de la clase Mensaje.
 */

#include "../include/Mensaje.h"
#include <sstream>

Mensaje::Mensaje(TipoTrama t, std::string rem, std::string dest, std::string msj, std::string tiempo)
    : tipo(t), remitente(rem), destinatario(dest), payload(msj), tiempo_envio(tiempo) {}

TipoTrama Mensaje::getTipo() const { return tipo; }
std::string Mensaje::getRemitente() const { return remitente; }
std::string Mensaje::getDestinatario() const { return destinatario; }
std::string Mensaje::getPayload() const { return payload; }
std::string Mensaje::getTiempoEnvio() const { return tiempo_envio; }

std::string Mensaje::serializar() const {
    return std::to_string(static_cast<int>(tipo)) + "|" + remitente + "|" + destinatario + "|" + tiempo_envio + "|" + payload;
}

Mensaje Mensaje::deserializar(const std::string& trama) {
    std::stringstream ss(trama);
    std::string item;
    std::vector<std::string> tokens;
    
    for (int i = 0; i < 4; ++i) {
        if (std::getline(ss, item, '|')) {
            tokens.push_back(item);
        } else {
            return Mensaje(TipoTrama::ERROR, "Sistema", "Todos", "Trama corrupta", "00:00:00");
        }
    }
    
    std::ostringstream rest;
    rest << ss.rdbuf();
    std::string payload = rest.str();
    
    return Mensaje(static_cast<TipoTrama>(std::stoi(tokens[0])), tokens[1], tokens[2], payload, tokens[3]);
}
