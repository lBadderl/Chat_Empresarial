/**
 * @file main_cliente.cpp
 * @brief Punto de entrada para el binario de la terminal corporativa.
 */

#include "../include/Cliente.h"
#include <iostream>

/**
 * @brief Inicializa la conexión local y arranca la interfaz de usuario.
 * @return 0 en terminación exitosa, 1 en fallo de red.
 */
int main() {
    Cliente terminal("Terminal_Empresarial");
    
    std::cout << "=== CONEXIÓN A LA RED CORPORATIVA ===" << std::endl;
    std::cout << "[*] Conectando al orquestador en 127.0.0.1:8080..." << std::endl;

    if (terminal.conectarServidor("127.0.0.1", 8080)) {
        terminal.iniciarChat();
    } else {
        std::cerr << "[-] Error critico: El orquestador no responde o esta apagado." << std::endl;
        return 1;
    }
    
    return 0;
}
