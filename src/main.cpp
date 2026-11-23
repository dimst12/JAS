#include <QApplication>

#include "gui/mainwindow.h"

/**
 * @brief Starts the GUI: the window opens empty, the video is chosen with the
 *        "Open..." button or by dropping a file on the window.
 *
 * Optional: ./JASApp video.mp4 opens the video right away.
 */
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    if (argc > 1) {
        window.openVideo(QString::fromLocal8Bit(argv[1]));
    }

    return app.exec();
}