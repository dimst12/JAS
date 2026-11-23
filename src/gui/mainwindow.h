//
// Created by dmytros on 11/4/26.
//

#pragma once

#include <QMainWindow>
#include <QString>
#include <QTimer>

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

#include "change_detector.h"

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;

/**
 * @brief Main window: opens a video, plays it and highlights where it changes.
 *
 * Every frame is split into a grid, each cell is hashed and compared with the
 * baseline frame (see ChangeDetector). Cells whose Hamming distance is >= the
 * threshold are painted red and surrounded by one yellow bounding box.
 * A video can be opened with the button or by dropping a file on the window.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    /**
     * @brief Creates the window and all widgets.
     * @param parent Parent widget (usually nullptr).
     */
    explicit MainWindow(QWidget *parent = nullptr);

    /**
     * @brief Opens a video file and shows its first frame (paused).
     * @param path Path to the video file.
     * @return true on success, false if the file could not be opened.
     */
    bool openVideo(const QString &path);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onOpenClicked();
    void onPlayClicked();
    void onStopClicked();
    void onSetReferenceClicked();
    void onTick();
    void onSeek(int frameIndex);
    void onSettingsChanged();
    void onThresholdChanged(int value);

private:
    void setPlaying(bool playing);
    void showFrame(const cv::Mat &frame);
    void render();

    cv::VideoCapture capture_;
    cv::Mat lastFrame_;
    ChangeDetector detector_;
    ChangeResult lastResult_;
    QTimer timer_;
    int totalFrames_ = 0;

    QLabel *view_;
    QLabel *statusLabel_;
    QLabel *thresholdLabel_;
    QPushButton *openButton_;
    QPushButton *playButton_;
    QPushButton *stopButton_;
    QPushButton *referenceButton_;
    QSlider *seekSlider_;
    QSlider *thresholdSlider_;
    QComboBox *algorithmBox_;
    QComboBox *modeBox_;
    QSpinBox *colsSpin_;
    QSpinBox *rowsSpin_;
};