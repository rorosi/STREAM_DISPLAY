#pragma once
#include <QObject>
#include <QImage>
#include <QTimer>
#include <QMutex>
#include <gst/gst.h>
#include <gst/app/gstappsink.h>
#include "App_LatencyAnalyzer.h"

struct StreamStats {
    float fps = 0.0f;
    int   resW = 0;
    int   resH = 0;
    QString codec;
    QString status = "Disconnected";
    float latencyEnc = 0.0f;
    float latencyDec = 0.0f;
    float latencyDisp = 0.0f;
};
Q_DECLARE_METATYPE(StreamStats)

class BaseViewer : public QObject {
    Q_OBJECT
public:
    explicit BaseViewer(QObject *parent = nullptr);
    ~BaseViewer() override;

    inline LatencyAnalyzer* latency() { return &latencyAnalyzer; }

    virtual bool start(const QString &uri) = 0;
    virtual void stop();

    bool saveSnapshot(const QString &path);
    QImage lastFrame;

signals:
    void newFrame(const QImage &img);
    void statsUpdated(const StreamStats &stats);
    void errorOccurred(const QString &msg);

protected:
    GstElement *pipeline = nullptr;
    GstElement *appsink  = nullptr;

    static GstFlowReturn onNewSample(GstAppSink *sink, gpointer user_data);
    void handleNewSample(GstSample *sample);

    void updateFpsAndEmit(int w, int h);
    void setCodecAndEmit(const QString &codec);
    void setStatus(const QString &status);

    // Shared GStreamer decoder probe helpers (used by RtspViewer and RtpViewer)
    static GstPadProbeReturn onDecoderSinkProbe(GstPad *, GstPadProbeInfo *info, gpointer user_data);
    static GstPadProbeReturn onDecoderSrcProbe(GstPad *, GstPadProbeInfo *info, gpointer user_data);
    static void attachDecoderProbes(GstBin *bin, GstElement *element, gpointer user_data);

    LatencyAnalyzer latencyAnalyzer;
    bool connected = false;
    QString lastStatus;
    QString lastCodec;

    QMutex frameMutex;   // protects lastFrameTime and connected
    std::chrono::steady_clock::time_point lastFrameTime;
    QTimer *statusTimer = nullptr;

    // FPS tracking (instance members — thread-safe since single GStreamer callback)
    std::chrono::steady_clock::time_point fpsLast;
    int fpsFrameCount = 0;
};
