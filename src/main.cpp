// SIBO | main.cpp
// Ponto de entrada e seleção da interface antes de iniciar o Qt.
// Organização e comentários para leitura acadêmica.

#include <QApplication>
#include <QMessageBox>
#include "Janela.h"

// Inicializa QApplication, configura a identidade do aplicativo e abre a janela.
int executarGrafico(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setOrganizationName("COLTEC");
    app.setApplicationName("BibliotecaDesktopDemo12");
    try
    {
        Janela janela;
        janela.show();
        return app.exec();
    }
    catch (const std::exception &e)
    {
        QMessageBox::critical(nullptr, "Erro", e.what());
        return 1;
    }
}

#include <iostream>
#include <string>
#include "ModoTerminal.h"
#ifdef _WIN32
#include <windows.h>
#endif

// Seleciona o modo de execução e configura a codificação do console no Windows.
int main(int argc, char **argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    // Escolhe a interface antes de inicializar o Qt.
    for (;;)
    {
        std::cout << "\n====================================================\n"
                  << "                        SIBO\n"
                  << "     Sistema Integrado de Biblioteca e Organização\n"
                  << "====================================================\n\n"
                  << "1 - Modo terminal\n"
                  << "2 - Modo gráfico\n"
                  << "0 - Encerrar\n\n====================================================\nEscolha uma opção: " << std::flush;
        std::string opcao;
        if (!std::getline(std::cin, opcao) || opcao == "0")
            return 0;
        if (opcao == "1")
        {
            QCoreApplication app(argc, argv);
            app.setOrganizationName("COLTEC");
            app.setApplicationName("BibliotecaDesktopDemo12");
            executarTerminal();
            continue;
        }
        if (opcao == "2")
            return executarGrafico(argc, argv);
        std::cout << "Opção inválida.\n";
    }
}
