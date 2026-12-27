/**
 * @file Servidor.cpp
 * @brief Implementación de concurrencia, enrutamiento y persistencia en disco del Orquestador.
 */

#include "../include/Servidor.h"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <vector>
#include <sstream>

std::vector<std::thread> hilos_clientes;

/**
 * @brief Sanitiza cadenas eliminando retornos de carro y espacios invisibles.
 * @param s Referencia a la cadena a limpiar.
 */
void clean_str(std::string& s) {
    while(!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
    while(!s.empty() && (s.front() == '\r' || s.front() == '\n' || s.front() == ' ')) s.erase(0, 1);
}

Servidor::Servidor(int puerto) {
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == 0) exit(EXIT_FAILURE);

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    address.sin_port = htons(puerto);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) exit(EXIT_FAILURE);

    archivo_log.open("auditoria_seguridad.log", std::ios::app);
    cargarUsuarios();
}

Servidor::~Servidor() {
    close(server_fd);
    if (archivo_log.is_open()) archivo_log.close();
    for(auto& hilo : hilos_clientes) {
        if(hilo.joinable()) hilo.join();
    }
}

void Servidor::cargarUsuarios() {
    std::unique_lock<std::mutex> lock(mtx_db);
    std::ifstream file("usuarios.txt");
    
    if (!file.is_open()) {
        std::ofstream out("usuarios.txt");
        out << "999,admin123,Director,CEO,admin\n";
        out << "101,pass123,Alice,IT,estandar\n";
        out << "102,pass123,Bob,QA,estandar\n";
        out.close();
        file.open("usuarios.txt");
    }
    
    db_usuarios.clear();
    std::string line;
    while (std::getline(file, line)) {
        clean_str(line);
        if (line.empty()) continue; 
        
        std::stringstream ss(line);
        std::string id, pass, nom, dep, rol;
        
        if (std::getline(ss, id, ',') && std::getline(ss, pass, ',') &&
            std::getline(ss, nom, ',') && std::getline(ss, dep, ',') && std::getline(ss, rol)) {
            
            clean_str(id); clean_str(pass); clean_str(nom); clean_str(dep); clean_str(rol);
            
            if (!id.empty()) {
                db_usuarios[id] = {id, pass, nom, dep, rol};
            }
        }
    }
}

void Servidor::guardarUsuarios() {
    std::unique_lock<std::mutex> lock(mtx_db);
    std::ofstream out("usuarios.txt", std::ios::trunc);
    for (const auto& par : db_usuarios) {
        Usuario u = par.second;
        out << u.id << "," << u.password << "," << u.nombre << "," << u.departamento << "," << u.rol << "\n";
    }
}

void Servidor::registrarLog(const std::string& tipo, const std::string& datos) {
    std::unique_lock<std::mutex> lock(mtx_log); 
    if (archivo_log.is_open()) {
        archivo_log << tipo << "|||" << datos << std::endl;
        archivo_log.flush(); 
        std::cout << "[" << tipo << "] " << datos << std::endl;
    }
}

std::string Servidor::aplicarCifradoSimetrico(const std::string& texto) {
    std::string resultado = texto;
    for (char& c : resultado) {
        if (isalpha(c)) {
            char base = islower(c) ? 'a' : 'A';
            c = (c - base + 13) % 26 + base;
        }
    }
    return resultado;
}

void Servidor::procesarComando(const Mensaje& msj, int client_socket) {
    std::string remitente = msj.getRemitente();
    clean_str(remitente);
    
    bool es_admin = false;
    {
        std::unique_lock<std::mutex> lock(mtx_db);
        if (db_usuarios.count(remitente) && db_usuarios[remitente].rol == "admin") es_admin = true;
    }

    if (!es_admin) {
        Mensaje resp(TipoTrama::ERROR, "Orquestador", remitente, "Permisos insuficientes", "N/A");
        std::string trama = resp.serializar();
        send(client_socket, trama.c_str(), trama.length(), 0);
        return;
    }

    std::string comando = msj.getPayload();
    clean_str(comando);
    std::string respuesta = "";

    if (comando == "/online") {
        std::unique_lock<std::mutex> lock(mtx_sesiones);
        std::unique_lock<std::mutex> lock_db(mtx_db);
        respuesta = "Usuarios en linea:\n";
        
        for (const auto& par : sesiones_activas) {
            if (db_usuarios.count(par.first)) {
                Usuario u = db_usuarios.at(par.first);
                respuesta += "- ID: " + u.id + " | " + u.nombre + " (" + u.departamento + ")\n";
            } else {
                respuesta += "- ID: " + par.first + " | [Datos Desincronizados]\n";
            }
        }
    } 
    else if (comando == "/logs") {
        std::unique_lock<std::mutex> lock(mtx_log);
        std::ifstream archivo("auditoria_seguridad.log");
        std::string linea;
        respuesta = "=== LOGS DESCIFRADOS ===\n";
        while (std::getline(archivo, linea)) {
            size_t pos = linea.find("|||");
            if (pos != std::string::npos) {
                std::string tipo = linea.substr(0, pos);
                std::string contenido = linea.substr(pos + 3);
                
                if (tipo == "MENSAJE") {
                    size_t pos_sep = contenido.find("::");
                    if (pos_sep != std::string::npos) {
                        std::string ruta = contenido.substr(0, pos_sep);
                        std::string payload = contenido.substr(pos_sep + 2);
                        respuesta += "[MENSAJE] " + ruta + " -> " + aplicarCifradoSimetrico(payload) + "\n";
                    }
                } else {
                    respuesta += "[" + tipo + "] " + contenido + "\n";
                }
            }
        }
    }
    else {
        respuesta = "Comando no reconocido.";
    }

    Mensaje resp(TipoTrama::RESPUESTA, "Orquestador", remitente, respuesta, "N/A");
    std::string trama = resp.serializar();
    send(client_socket, trama.c_str(), trama.length(), 0);
}

void Servidor::manejarCliente(int client_socket) {
    char buffer[2048] = {0};
    std::string id_actual = "";

    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int valread = read(client_socket, buffer, 2048);
        
        if (valread <= 0) {
            if (!id_actual.empty()) {
                std::unique_lock<std::mutex> lock(mtx_sesiones);
                sesiones_activas.erase(id_actual);
                registrarLog("SISTEMA", "Desconexion: ID " + id_actual);
            }
            close(client_socket);
            break;
        }

        Mensaje msj = Mensaje::deserializar(buffer);

        if (msj.getTipo() == TipoTrama::LOGIN) {
            cargarUsuarios(); 
            
            std::string id = msj.getRemitente();
            std::string pass = msj.getPayload();
            
            clean_str(id);
            clean_str(pass);
            
            bool login_valido = false;
            std::string nombre_usr;
            {
                std::unique_lock<std::mutex> lock(mtx_db);
                if (db_usuarios.count(id) && db_usuarios[id].password == pass) {
                    login_valido = true;
                    nombre_usr = db_usuarios[id].nombre;
                }
            }

            if (login_valido) {
                id_actual = id;
                std::unique_lock<std::mutex> lock(mtx_sesiones);
                sesiones_activas[id] = client_socket;
                
                Mensaje exito(TipoTrama::RESPUESTA, "Orquestador", id, "Login exitoso. Bienvenido " + nombre_usr, "N/A");
                std::string trama = exito.serializar();
                send(client_socket, trama.c_str(), trama.length(), 0);
                registrarLog("SISTEMA", "Login exitoso: ID " + id);
            } else {
                Mensaje fallo(TipoTrama::ERROR, "Orquestador", id, "Credenciales invalidas", "N/A");
                std::string trama = fallo.serializar();
                send(client_socket, trama.c_str(), trama.length(), 0);
            }
        } 
        else if (msj.getTipo() == TipoTrama::COMANDO) {
            procesarComando(msj, client_socket);
        }
        else if (msj.getTipo() == TipoTrama::TEXTO) {
            registrarLog("MENSAJE", msj.getRemitente() + " a " + msj.getDestinatario() + "::" + msj.getPayload());
            
            std::unique_lock<std::mutex> lock(mtx_sesiones);
            std::string id_destino = msj.getDestinatario();
            clean_str(id_destino);
            
            if (sesiones_activas.count(id_destino)) {
                Usuario remitente;
                {
                    std::unique_lock<std::mutex> lock_db(mtx_db);
                    remitente = db_usuarios[msj.getRemitente()];
                }
                
                std::string firma = msj.getRemitente() + " - " + remitente.nombre + " (" + remitente.departamento + ")";
                Mensaje msj_forward(TipoTrama::TEXTO, firma, id_destino, msj.getPayload(), msj.getTiempoEnvio());
                std::string trama = msj_forward.serializar();
                send(sesiones_activas[id_destino], trama.c_str(), trama.length(), 0);
            } else {
                Mensaje error(TipoTrama::ERROR, "Orquestador", msj.getRemitente(), "El ID '" + id_destino + "' no esta en linea.", "N/A");
                std::string trama_error = error.serializar();
                send(client_socket, trama_error.c_str(), trama_error.length(), 0);
            }
        }
    }
}

void Servidor::iniciar() {
    if (listen(server_fd, 10) < 0) exit(EXIT_FAILURE);
    std::cout << "Orquestador iniciado. Escuchando en 127.0.0.1..." << std::endl;
    while (true) {
        struct sockaddr_in client_address;
        socklen_t addrlen = sizeof(client_address);
        int new_socket = accept(server_fd, (struct sockaddr *)&client_address, &addrlen);
        if (new_socket < 0) continue;
        hilos_clientes.push_back(std::thread(&Servidor::manejarCliente, this, new_socket));
    }
}
