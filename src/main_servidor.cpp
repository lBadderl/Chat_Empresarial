/**
 * @file main_servidor.cpp
 * @brief Punto de entrada para el demonio Orquestador.
 */

#include "../include/Servidor.h"
#include <iostream>

/**
 * @brief Inicializa y expone el socket principal del servidor.
 * @return 0 en terminación exitosa.
 */
int main() {
    int puerto = 8080; 
    
    std::cout << "=== SISTEMA DE COMUNICACIÓN EMPRESARIAL ===" << std::endl;
    std::cout << "[*] Inicializando orquestador de seguridad..." << std::endl;
    
    Servidor orquestador(puerto);
    orquestador.iniciar();
    
    return 0;
}
