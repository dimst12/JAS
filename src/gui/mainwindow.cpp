//
// Created by dmytros on 11/4/26.
//

#include "mainwindow.h"

#include <algorithm>

#include <QComboBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QMessageBox>
#include <QMimeData>
#include <QPixmap>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

#include <opencv2/imgproc.hpp>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("JAS - video change detector");
    setAcceptDrops(true);
    resize(1000, 720);

    view_ = new QLabel("Open a video or drop a file here");
    view_->setAlignment(Qt::AlignCenter);
    view_->setMinimumSize(320, 180);
    view_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    view_->setStyleSheet("background-color: #111; color: #aaa;");

    seekSlider_ = new QSlider(Qt::Horizontal);
    seekSlider_->setEnabled(false);

    openButton_ = new QPushButton("Open...");
    playButton_ = new QPushButton("Play");
    stopButton_ = new QPushButton("Stop");
    referenceButton_ = new QPushButton("Set reference");
    referenceButton_->setToolTip("Use the current frame as the reference frame");

    algorithmBox_ = new QComboBox;
    for (int i = 0; i < static_cast<int>(HashAlgorithm::Count); i++) {
        algorithmBox_->addItem(algorithmName(static_cast<HashAlgorithm>(i)));
    }
    algorithmBox_->setCurrentIndex(static_cast<int>(HashAlgorithm::Difference));

    modeBox_ = new QComboBox;
    modeBox_->addItem("Previous frame (motion)");
    modeBox_->addItem("Reference frame (deviation)");

    colsSpin_ = new QSpinBox;
    colsSpin_->setRange(1, 64);
    colsSpin_->setValue(16);
    rowsSpin_ = new QSpinBox;
    rowsSpin_->setRange(1, 64);
    rowsSpin_->setValue(9);

    thresholdSlider_ = new QSlider(Qt::Horizontal);
    thresholdSlider_->setRange(1, 32);
    thresholdSlider_->setValue(8);
    thresholdLabel_ = new QLabel;
    thresholdLabel_->setMinimumWidth(60);

    statusLabel_ = new QLabel("No video");

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(openButton_);
    buttons->addWidget(playButton_);
    buttons->addWidget(stopButton_);
    buttons->addWidget(referenceButton_);
    buttons->addStretch();

    auto *settings = new QHBoxLayout;
    settings->addWidget(new QLabel("Hash:"));
    settings->addWidget(algorithmBox_);
    settings->addWidget(new QLabel("Compare with:"));
    settings->addWidget(modeBox_);
    settings->addWidget(new QLabel("Grid:"));
    settings->addWidget(colsSpin_);
    settings->addWidget(new QLabel("x"));
    settings->addWidget(rowsSpin_);
    settings->addWidget(new QLabel("Threshold:"));
    settings->addWidget(thresholdSlider_, 1);
    settings->addWidget(thresholdLabel_);

    auto *layout = new QVBoxLayout;
    layout->addWidget(view_, 1);
    layout->addWidget(seekSlider_);
    layout->addLayout(buttons);
    layout->addLayout(settings);
    layout->addWidget(statusLabel_);

    auto *central = new QWidget;
    central->setLayout(layout);
    setCentralWidget(central);

    connect(openButton_, &QPushButton::clicked, this, &MainWindow::onOpenClicked);
    connect(playButton_, &QPushButton::clicked, this, &MainWindow::onPlayClicked);
    connect(stopButton_, &QPushButton::clicked, this, &MainWindow::onStopClicked);
    connect(referenceButton_, &QPushButton::clicked, this, &MainWindow::onSetReferenceClicked);
    connect(seekSlider_, &QSlider::sliderMoved, this, &MainWindow::onSeek);
    connect(thresholdSlider_, &QSlider::valueChanged, this, &MainWindow::onThresholdChanged);
    connect(algorithmBox_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSettingsChanged);
    connect(modeBox_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSettingsChanged);
    connect(colsSpin_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onSettingsChanged);
    connect(rowsSpin_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onSettingsChanged);
    connect(&timer_, &QTimer::timeout, this, &MainWindow::onTick);

    onThresholdChanged(thresholdSlider_->value());
    onSettingsChanged();

    playButton_->setEnabled(false);
    stopButton_->setEnabled(false);
    referenceButton_->setEnabled(false);
}

bool MainWindow::openVideo(const QString &path) {
    cv::VideoCapture capture(path.toStdString());
    if (!capture.isOpened()) {
        QMessageBox::warning(this, "Error", "Could not open the video:\n" + path);
        return false;
    }

    setPlaying(false);
    capture_ = capture;
    totalFrames_ = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_COUNT));

    double fps = capture_.get(cv::CAP_PROP_FPS);
    if (fps < 1.0 || fps > 240.0) {
        fps = 25.0;
    }
    timer_.setInterval(static_cast<int>(1000.0 / fps));

    seekSlider_->setRange(0, std::max(0, totalFrames_ - 1));
    seekSlider_->setValue(0);
    seekSlider_->setEnabled(totalFrames_ > 1);
    playButton_->setEnabled(true);
    stopButton_->setEnabled(true);
    referenceButton_->setEnabled(true);
    setWindowTitle("JAS - " + path);

    detector_.reset();
    cv::Mat frame;
    if (capture_.read(frame)) {
        showFrame(frame);
    }
    return true;
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent *event) {
    const QList<QUrl> urls = event->mimeData()->urls();
    if (!urls.isEmpty() && urls.first().isLocalFile()) {
        openVideo(urls.first().toLocalFile());
    }
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    render();
}

void MainWindow::onOpenClicked() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Open video", QString(),
        "Video (*.mp4 *.avi *.mkv *.mov *.webm *.m4v);;All files (*)");
    if (!path.isEmpty()) {
        openVideo(path);
    }
}

void MainWindow::onPlayClicked() {
    if (!capture_.isOpened()) {
        return;
    }
    if (timer_.isActive()) {
        setPlaying(false);
        return;
    }

    // the video has ended: start again from the beginning
    if (totalFrames_ > 0 && capture_.get(cv::CAP_PROP_POS_FRAMES) >= totalFrames_) {
        capture_.set(cv::CAP_PROP_POS_FRAMES, 0);
        detector_.reset();
    }
    setPlaying(true);
}

void MainWindow::onStopClicked() {
    if (!capture_.isOpened()) {
        return;
    }
    setPlaying(false);
    capture_.set(cv::CAP_PROP_POS_FRAMES, 0);
    seekSlider_->setValue(0);
    detector_.reset();

    cv::Mat frame;
    if (capture_.read(frame)) {
        showFrame(frame);
    }
}

void MainWindow::onSetReferenceClicked() {
    if (lastFrame_.empty()) {
        return;
    }
    // the next processed frame becomes the baseline
    detector_.reset();
    lastResult_ = detector_.process(lastFrame_);
    render();
}

void MainWindow::onTick() {
    cv::Mat frame;
    if (!capture_.read(frame)) {
        setPlaying(false);  // end of the video
        return;
    }
    seekSlider_->setValue(static_cast<int>(capture_.get(cv::CAP_PROP_POS_FRAMES)) - 1);
    showFrame(frame);
}

void MainWindow::onSeek(int frameIndex) {
    if (!capture_.isOpened()) {
        return;
    }
    capture_.set(cv::CAP_PROP_POS_FRAMES, frameIndex);

    // a stale previous frame would give false changes after a jump
    if (modeBox_->currentIndex() == static_cast<int>(CompareMode::PreviousFrame)) {
        detector_.reset();
    }

    cv::Mat frame;
    if (capture_.read(frame)) {
        showFrame(frame);
    }
}

void MainWindow::onSettingsChanged() {
    detector_.setAlgorithm(static_cast<HashAlgorithm>(algorithmBox_->currentIndex()));
    detector_.setMode(static_cast<CompareMode>(modeBox_->currentIndex()));
    detector_.setGrid(colsSpin_->value(), rowsSpin_->value());
    referenceButton_->setVisible(modeBox_->currentIndex() ==
                                 static_cast<int>(CompareMode::ReferenceFrame));

    // recompute the current frame with the new settings
    if (!lastFrame_.empty()) {
        lastResult_ = detector_.process(lastFrame_);
        render();
    }
}

void MainWindow::onThresholdChanged(int value) {
    thresholdLabel_->setText(QString("%1 / 64").arg(value));
    render();
}

void MainWindow::setPlaying(bool playing) {
    if (playing) {
        timer_.start();
    } else {
        timer_.stop();
    }
    playButton_->setText(playing ? "Pause" : "Play");
}

void MainWindow::showFrame(const cv::Mat &frame) {
    lastFrame_ = frame;
    lastResult_ = detector_.process(frame);
    render();
}

void MainWindow::render() {
    if (lastFrame_.empty()) {
        return;
    }

    cv::Mat out = lastFrame_.clone();
    const int threshold = thresholdSlider_->value();

    // paint changed cells on a copy and blend it with the frame
    cv::Mat overlay = out.clone();
    cv::Rect box;
    int changed = 0;
    for (size_t i = 0; i < lastResult_.cells.size(); i++) {
        if (lastResult_.distances[i] >= threshold) {
            cv::rectangle(overlay, lastResult_.cells[i], cv::Scalar(0, 0, 255), cv::FILLED);
            box = (changed == 0) ? lastResult_.cells[i] : (box | lastResult_.cells[i]);
            changed++;
        }
    }
    if (changed > 0) {
        cv::addWeighted(overlay, 0.4, out, 0.6, 0, out);
        cv::rectangle(out, box, cv::Scalar(0, 255, 255), 2);
    }

    cv::Mat rgb;
    if (out.channels() == 1) {
        cv::cvtColor(out, rgb, cv::COLOR_GRAY2RGB);
    } else {
        cv::cvtColor(out, rgb, cv::COLOR_BGR2RGB);
    }
    const QImage image(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step),
                       QImage::Format_RGB888);
    view_->setPixmap(QPixmap::fromImage(image).scaled(
        view_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));

    const int pos = static_cast<int>(capture_.get(cv::CAP_PROP_POS_FRAMES));
    statusLabel_->setText(
        QString("Frame %1 / %2   |   whole frame distance: %3 / 64   |   changed cells: %4 / %5")
            .arg(pos)
            .arg(totalFrames_)
            .arg(lastResult_.globalDistance)
            .arg(changed)
            .arg(lastResult_.cells.size()));
}
