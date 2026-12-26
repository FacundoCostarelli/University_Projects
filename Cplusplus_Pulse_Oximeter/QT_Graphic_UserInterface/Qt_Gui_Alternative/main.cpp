/* [ESP] Inicia la interfaz Qt alternativa.
 * [ENG] Starts the alternative Qt interface. */
#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}
