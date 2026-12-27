cmake_minimum_required(VERSION 3.20)

project(ChatEmpresarial)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

#archivos fuente
file(GLOB SOURCES_COMUNES "src/Mensaje.cpp")

#ejecutable
add_executable(servidor_app src/main_servidor.cpp src/Servidor.cpp ${SOURCES_COMUNES})
add_executable(cliente_app src/main_cliente.cpp src/Cliente.cpp ${SOURCES_COMUNES})

target_include_directories(servidor_app PUBLIC include)
target_include_directories(cliente_app PUBLIC include)

find_package(Threads REQUIRED)
#vinculación de hilos
target_link_libraries(servidor_app PUBLIC Threads::Threads)
target_link_libraries(cliente_app PUBLIC Threads::Threads)
