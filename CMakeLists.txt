cmake_minimum_required(VERSION 3.16)
project(BibliotecaDesktop LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(SIBO_GUI "Compilar interface grafica Qt" ON)
if(NOT SIBO_GUI)
    message(FATAL_ERROR "Use SIBO_GUI=ON para o executável integrado.")
endif()
if(SIBO_GUI)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
set(CMAKE_AUTORCC ON)
add_executable(Biblioteca src/main.cpp src/main_terminal.cpp src/Janela.cpp src/Biblioteca.cpp src/Sistema.cpp src/Usuario.cpp src/Livro.cpp src/OperacaoCirculacao.cpp src/Emprestimo.cpp src/Devolucao.cpp src/Renovacao.cpp src/ItemAcervo.cpp src/Historico.cpp src/EmailService.cpp assets.qrc)
target_include_directories(Biblioteca PRIVATE include)
target_link_libraries(Biblioteca PRIVATE Qt6::Widgets)

# Mantem literais acentuados em UTF-8 no Windows, independentemente da
# pagina de codigo padrao do compilador (MinGW ou MSVC).
if(MSVC)
    target_compile_options(Biblioteca PRIVATE /utf-8)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(Biblioteca PRIVATE -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

# Script de envio acompanha o executável; caminho-fonte serve ao desenvolvimento.
target_compile_definitions(Biblioteca PRIVATE BIB_EMAIL_SCRIPT="${CMAKE_CURRENT_SOURCE_DIR}/gmail_oauth.py")
configure_file(gmail_oauth.py "${CMAKE_CURRENT_BINARY_DIR}/gmail_oauth.py" COPYONLY)

if(WIN32)
    target_link_libraries(Biblioteca PRIVATE crypt32)
endif()

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/assets")
configure_file(assets/email_signature.png "${CMAKE_CURRENT_BINARY_DIR}/assets/email_signature.png" COPYONLY)

# Nome exclusivo para evitar executar o binário antigo Biblioteca.exe.
set_target_properties(Biblioteca PROPERTIES OUTPUT_NAME "SIBO")

endif()
