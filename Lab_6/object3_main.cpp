#include <QApplication>

#include "object3_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Object3Window window;
    window.show();
    return app.exec();
}