#include <QApplication>
#include "SimpleQtElevator.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    SimpleQtElevator window;
    window.show();

    return app.exec();
}
