#pragma once
#include <QObject>
#include <QImage>
#include "App_BaseViewer.h"
#include "App_RtpViewer.h"
#include "App_RtspViewer.h"

#include <opencv2/opencv.hpp>

class StreamViewer : public BaseViewer
{
    Q_OBJECT
public:
    explicit StreamViewer(QObject *parent = nullptr);
    ~StreamViewer();

    bool start(const QString &uri);
    void stop();

    bool saveSnapshot(const QString &path);
    bool startRecord(const QString &path, double fps = 30.0);
    void stopRecord();
    bool isRecording() const { return recording; }

signals:
    void newFrame(const QImage &img);
    void statsUpdated(const StreamStats &stats);
    void errorOccurred(const QString &message);

private:
    void connectViewer(QObject *viewerObj);

    QObject *activeViewer = nullptr;
    QString currentUri;

    bool recording = false;
    cv::VideoWriter writer;
    double recordFps = 30.0;
    QSize recordSize;
    QMetaObject::Connection recordConn;  // startRecord 시 연결, stopRecord 시 해제
};
