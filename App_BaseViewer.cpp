#include "App_BaseViewer.h"
#include <QDebug>
#include <gst/video/video.h>
#include <chrono>
using namespace std::chrono;

BaseViewer::BaseViewer(QObject *parent)
    : QObject(parent)
{
    lastFrameTime = steady_clock::now();
    fpsLast       = steady_clock::now();
    fpsFrameCount = 0;

    // 🔸 연결 상태 주기적으로 확인 (2초 이상 프레임 없으면 Disconnected)
    statusTimer = new QTimer(this);
    connect(statusTimer, &QTimer::timeout, [this]() {
        bool shouldDisconnect = false;
        {
            QMutexLocker lk(&frameMutex);
            if (connected) {
                auto now = steady_clock::now();
                double diffMs = duration_cast<milliseconds>(now - lastFrameTime).count();
                if (diffMs > 2000.0) {
                    connected = false;
                    shouldDisconnect = true;
                }
            }
        }
        if (shouldDisconnect) {
            setStatus("Disconnected");
            qDebug() << "[STATUS] Disconnected (timeout)";
        }
    });
    statusTimer->start(1000);
}

BaseViewer::~BaseViewer() {
    stop();
}

// =====================================================
// 🔹 스트림 중지
// =====================================================
void BaseViewer::stop()
{
    if (pipeline) {
        gst_element_set_state(pipeline, GST_STATE_NULL);
        gst_object_unref(pipeline);
        pipeline = nullptr;
        appsink = nullptr;
    }

    {
        QMutexLocker lk(&frameMutex);
        if (connected) {
            connected = false;
        } else {
            return;
        }
    }
    setStatus("Disconnected");
}

// =====================================================
// 🔹 appsink → 새 프레임 콜백
// =====================================================
GstFlowReturn BaseViewer::onNewSample(GstAppSink *sink, gpointer user_data)
{
    auto *self = static_cast<BaseViewer*>(user_data);
    GstSample *sample = gst_app_sink_pull_sample(sink);
    if (!sample) return GST_FLOW_ERROR;

    self->handleNewSample(sample);
    gst_sample_unref(sample);
    return GST_FLOW_OK;
}

// =====================================================
// 🔹 프레임 처리
// =====================================================
void BaseViewer::handleNewSample(GstSample *sample)
{
    latencyAnalyzer.markDisplayOutput();

    // ✅ 첫 프레임 수신 시에만 Connected 전환
    bool wasDisconnected = false;
    {
        QMutexLocker lk(&frameMutex);
        lastFrameTime = steady_clock::now();
        if (!connected) {
            connected = true;
            wasDisconnected = true;
        }
    }
    if (wasDisconnected)
        setStatus("Connected");

    GstBuffer *buffer = gst_sample_get_buffer(sample);
    GstCaps *caps = gst_sample_get_caps(sample);
    GstStructure *s = gst_caps_get_structure(caps, 0);

    int width = 0, height = 0;
    gst_structure_get_int(s, "width", &width);
    gst_structure_get_int(s, "height", &height);

    if (width <= 0 || height <= 0) {
        qWarning() << "[FRAME] Invalid dimensions:" << width << "x" << height;
        return;
    }

    GstMapInfo map;
    if (gst_buffer_map(buffer, &map, GST_MAP_READ)) {
        QImage img(map.data, width, height, QImage::Format_RGB888);
        lastFrame = img.copy();          // 단일 복사 후 재사용
        emit newFrame(lastFrame);
        gst_buffer_unmap(buffer, &map);
    }

    updateFpsAndEmit(width, height);
}

// =====================================================
// 🔹 FPS 계산 및 통계 전송
// =====================================================
void BaseViewer::updateFpsAndEmit(int w, int h)
{
    fpsFrameCount++;

    auto now = steady_clock::now();
    double diff = duration_cast<milliseconds>(now - fpsLast).count();
    if (diff >= 1000.0) {
        double fps = (fpsFrameCount * 1000.0) / diff;
        fpsFrameCount = 0;
        fpsLast = now;

        StreamStats s{};
        s.fps = fps;
        s.resW = w;
        s.resH = h;
        s.codec = lastCodec;
        s.status = lastStatus;
        s.latencyDec = latencyAnalyzer.getDecodeLatencyMs();
        s.latencyDisp = latencyAnalyzer.getDisplayLatencyMs();

        emit statsUpdated(s);
    }
}

// =====================================================
// 🔹 코덱명 업데이트
// =====================================================
void BaseViewer::setCodecAndEmit(const QString &codec)
{
    lastCodec = codec;
    StreamStats s{};
    s.codec = codec;
    s.status = lastStatus;
    emit statsUpdated(s);
}

// =====================================================
// 🔹 상태 변경
// =====================================================
void BaseViewer::setStatus(const QString &status)
{
    lastStatus = status;
    StreamStats s{};
    s.status = lastStatus;
    emit statsUpdated(s);
}

// =====================================================
// 🔹 공유 디코더 Probe (RtspViewer / RtpViewer 공용)
// =====================================================
GstPadProbeReturn BaseViewer::onDecoderSinkProbe(GstPad *, GstPadProbeInfo *info, gpointer user_data)
{
    if (GST_PAD_PROBE_INFO_TYPE(info) & GST_PAD_PROBE_TYPE_BUFFER) {
        auto *self = static_cast<BaseViewer*>(user_data);
        self->latency()->markDecodeInput();
    }
    return GST_PAD_PROBE_OK;
}

GstPadProbeReturn BaseViewer::onDecoderSrcProbe(GstPad *, GstPadProbeInfo *info, gpointer user_data)
{
    if (GST_PAD_PROBE_INFO_TYPE(info) & GST_PAD_PROBE_TYPE_BUFFER) {
        auto *self = static_cast<BaseViewer*>(user_data);
        self->latency()->markDecodeOutput();
    }
    return GST_PAD_PROBE_OK;
}

void BaseViewer::attachDecoderProbes(GstBin *, GstElement *element, gpointer user_data)
{
    const gchar *name    = gst_element_get_name(element);
    const gchar *factory = GST_OBJECT_NAME(gst_element_get_factory(element));

    bool isDecoder =
        g_strrstr(name, "dec")          || g_strrstr(factory, "dec")          ||
        g_str_has_prefix(name, "jpegdec")  || g_str_has_prefix(factory, "jpegdec")  ||
        g_str_has_prefix(name, "avdec_")   || g_str_has_prefix(factory, "avdec_")   ||
        g_str_has_prefix(name, "v4l2")     || g_str_has_prefix(factory, "v4l2")     ||
        g_str_has_prefix(name, "omx")      || g_str_has_prefix(factory, "omx")      ||
        g_str_has_prefix(name, "nvv4l2")   || g_str_has_prefix(factory, "nvv4l2");

    if (!isDecoder)
        return;

    qDebug() << "[DECODE] Found decoder:" << name << "(" << factory << ")";

    if (GstPad *sinkPad = gst_element_get_static_pad(element, "sink")) {
        gst_pad_add_probe(sinkPad, GST_PAD_PROBE_TYPE_BUFFER,
                          (GstPadProbeCallback)onDecoderSinkProbe, user_data, nullptr);
        gst_object_unref(sinkPad);
    }

    if (GstPad *srcPad = gst_element_get_static_pad(element, "src")) {
        gst_pad_add_probe(srcPad, GST_PAD_PROBE_TYPE_BUFFER,
                          (GstPadProbeCallback)onDecoderSrcProbe, user_data, nullptr);
        gst_object_unref(srcPad);
    }
}
