#pragma once
#include <QObject>
#include <QImage>
#include "App_BaseViewer.h"
#include "App_RtpViewer.h"
#include "App_RtspViewer.h"
#include "App_Setting.h"

#include <opencv2/opencv.hpp>

class StreamViewer : public BaseViewer
{
    Q_OBJECT
public:
    explicit StreamViewer(QObject *parent = nullptr);
    ~StreamViewer();

    bool start(const QString &uri) override;
    void stop() override;

    void setRtspLatency(int ms) { rtspLatencyMs = ms; }

    bool saveSnapshot(const QString &path);
    bool startRecord(const QString &path, const RecordConfig &cfg = RecordConfig{});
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
    int rtspLatencyMs = 200;

    bool recording = false;
    cv::VideoWriter writer;
    QMetaObject::Connection recordConn;
};
