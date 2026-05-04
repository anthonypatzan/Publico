#include "MainWindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("TaskScript Analyzer");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("USAC - LFP");

    MainWindow ventanaPrincipal;
    ventanaPrincipal.show();

    return app.exec();
}
