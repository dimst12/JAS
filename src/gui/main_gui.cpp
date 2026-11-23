//
// Created by dmytros on 11/4/26.
//

#include <QApplication>

#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    // optional: ./JASGui video.mp4
    if (argc > 1) {
        window.openVideo(QString::fromLocal8Bit(argv[1]));
    }

    return app.exec();
}
