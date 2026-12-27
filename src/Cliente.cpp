/**
 * @file Cliente.cpp
 * @brief Implementación de la lógica de red y cifrado del lado del cliente.
 */

#include "../include/Cliente.h"
#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <chrono>
#include <ctime>

Cliente::Cliente(std::string nombre) : nombre_departamento(nombre), socket_fd(-1) {}

bool Cliente::conectarServidor(std::string ip, int puerto) {
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        std::cerr << "Error al crear el socket del cliente." << std::endl;
        return false;
    }

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(puerto);

    if (inet_pton(AF_INET, ip.c_str(), &serv_addr.sin_addr) <= 0) {
        std::cerr << "Dirección inválida / No soportada: " << ip << std::endl;
        return false;
    }

    if (connect(socket_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        std::cerr << "Fallo en la conexión al orquestador." << std::endl;
        return false;
    }

    return true;
}

std::string Cliente::cifrarMensaje(const std::string& texto_plano) {
    std::string texto_cifrado = texto_plano;
    for (char& c : texto_cifrado) {
        if (isalpha(c)) {
            char base = islower(c) ? 'a' : 'A';
            c = (c - base + 13) % 26 + base;
        }
    }
    return texto_cifrado;
}

void Cliente::escucharMensajes() {
    char buffer[2048] = {0};
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int valread = read(socket_fd, buffer, 2048);
        
        if (valread <= 0) {
            std::cout << "\n[!] Conexión perdida con el orquestador." << std::endl;
            exit(0);
        }
        
        Mensaje msj = Mensaje::deserializar(buffer);

        if (msj.getTipo() == TipoTrama::ERROR) {
            std::cout << "\n[ERROR DEL SERVIDOR]: " << msj.getPayload() << "\n> " << std::flush;
        } 
        else if (msj.getTipo() == TipoTrama::RESPUESTA) {
            std::cout << "\n[SISTEMA]:\n" << msj.getPayload() << "\n> " << std::flush;
        }
        else if (msj.getTipo() == TipoTrama::TEXTO) {
            std::string texto_descifrado = cifrarMensaje(msj.getPayload());
            std::cout << "\n[" << msj.getTiempoEnvio() << "] Mensaje de " << msj.getRemitente() << ": " << texto_descifrado << "\n> " << std::flush;
        }
    }
}

void Cliente::iniciarChat() {
    std::string id_empleado, password;
    std::cout << "\n--- INICIO DE SESION EMPRESARIAL ---\n";
    
    while (true) {
        std::cout << "ID Empleado: ";
        std::getline(std::cin, id_empleado);
        std::cout << "Contrasena: ";
        std::getline(std::cin, password);

        Mensaje login(TipoTrama::LOGIN, id_empleado, "Orquestador", password, "N/A");
        std::string trama = login.serializar();
        send(socket_fd, trama.c_str(), trama.length(), 0);

        char buffer[2048] = {0};
        read(socket_fd, buffer, 2048);
        Mensaje resp = Mensaje::deserializar(buffer);
        
        if (resp.getTipo() == TipoTrama::ERROR) {
            std::cerr << "\n[!] Usuario o contrasena invalido, intente de nuevo.\n\n";
        } else {
            std::cout << "\n[SISTEMA]: " << resp.getPayload() << "\n";
            break;
        }
    }
    
    std::cout << "Comandos: '/online' (ver IDs), '/logs' (auditoria CEO), 'salir' (cerrar sesion).\n";

    std::thread hilo_escucha(&Cliente::escucharMensajes, this);
    hilo_escucha.detach();

    std::string id_destinatario, texto_plano;
    while (true) {
        std::cout << "> Destinatario (ID) o comando: ";
        std::getline(std::cin, id_destinatario);
        
        if (id_destinatario == "salir") break;

        TipoTrama tipo_envio = TipoTrama::TEXTO;
        std::string payload_final;

        if (id_destinatario.length() > 0 && id_destinatario[0] == '/') {
            tipo_envio = TipoTrama::COMANDO;
            payload_final = id_destinatario; 
            id_destinatario = "Orquestador";
        } else {
            std::cout << "> Mensaje: ";
            std::getline(std::cin, texto_plano);
            payload_final = cifrarMensaje(texto_plano);
        }

        auto t = std::time(nullptr);
        auto tm = *std::localtime(&t);
        char tiempo_str[20];
        strftime(tiempo_str, sizeof(tiempo_str), "%H:%M:%S", &tm);

        Mensaje msj(tipo_envio, id_empleado, id_destinatario, payload_final, std::string(tiempo_str));
        std::string trama_envio = msj.serializar();

        send(socket_fd, trama_envio.c_str(), trama_envio.length(), 0);
    }
    close(socket_fd);
}
