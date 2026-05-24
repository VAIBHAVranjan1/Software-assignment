#include <QApplication>
#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("LANChat");
    app.setApplicationDisplayName("LANChat – Peer-to-Peer");
    app.setOrganizationName("Intern Assignment");

    MainWindow window;
    window.show();

    return app.exec();
}
