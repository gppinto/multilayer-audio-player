#include <QApplication>
#include "MainWindow.h"
#include <iostream>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    // Set application info
    app.setApplicationName("MP3/WAV Multi-Player");
    app.setApplicationVersion("2.0 C++");
    app.setOrganizationName("High Performance Audio");
    
    // Create and show main window
    MainWindow window;
    window.show();
    
    std::cout << "MP3/WAV Multi-Player GUI - High Performance C++ Version" << std::endl;
    std::cout << "Optimizations: -O3 -march=native -flto -ffast-math" << std::endl;
    
    return app.exec();
}
