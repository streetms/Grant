#include "BleAuthentication.h"
#include "MainWindow.h"

#include <QApplication>

#include <string_view>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Grant"));

    if (argc == 2 && std::string_view{argv[1]} == "--store-prototype-key") {
        return storePrototypeKey();
    }

    MainWindow window;
    window.show();
    return app.exec();
}
