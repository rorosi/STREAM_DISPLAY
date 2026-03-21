#include "App_RtspViewer.h"
#include <QDebug>
#include <gst/video/video.h>

RtspViewer::RtspViewer(QObject *parent)
    : BaseViewer(parent)
{
}

bool RtspViewer::start(const QString &uri)
{
    stop();

    // decodebin 자동 협상 파이프라인
    QString desc = QString(
        "rtspsrc name=src location=%1 latency=%2 ! "
        "rtpjitterbuffer ! decodebin name=decoder ! "
        "videoconvert ! video/x-raw,format=RGB ! "
        "appsink name=appsink emit-signals=true sync=false"
    ).arg(uri).arg(latencyMs);

    GError *err = nullptr;
    pipeline = gst_parse_launch(desc.toUtf8().constData(), &err);
    if (!pipeline || err) {
        emit errorOccurred(err ? QString::fromUtf8(err->message)
                               : "Pipeline creation failed");
        if (err) g_error_free(err);
        if (pipeline) {
            gst_object_unref(pipeline);
            pipeline = nullptr;
        }
        return false;
    }

    // 🔸 rtspsrc pad-added → 코덱 감지
    if (auto *src = gst_bin_get_by_name(GST_BIN(pipeline), "src")) {
        g_signal_connect(src, "pad-added", G_CALLBACK(RtspViewer::onSrcPadAdded), this);
        gst_object_unref(src);
    }

    // 🔸 decodebin 내부 요소 감시 (BaseViewer 공용 헬퍼 사용)
    if (auto *decoder = gst_bin_get_by_name(GST_BIN(pipeline), "decoder")) {
        g_signal_connect(decoder, "element-added",
                         G_CALLBACK(BaseViewer::attachDecoderProbes), this);
        gst_object_unref(decoder);
    }

    // 🔸 appsink 연결
    appsink = gst_bin_get_by_name(GST_BIN(pipeline), "appsink");
    if (!appsink) {
        emit errorOccurred("appsink not found");
        stop();
        return false;
    }
    g_signal_connect(appsink, "new-sample", G_CALLBACK(BaseViewer::onNewSample), this);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    return true;
}

// =====================================================
// 🔹 코덱 감지 (RTSP source → SDP 기반)
// =====================================================
void RtspViewer::onSrcPadAdded(GstElement *, GstPad *pad, gpointer user_data)
{
    auto *self = static_cast<RtspViewer*>(user_data);
    GstCaps *caps = gst_pad_get_current_caps(pad);
    if (!caps)
        return;

    GstStructure *s = gst_caps_get_structure(caps, 0);
    const gchar *encoding_name = gst_structure_get_string(s, "encoding-name");
    QString codec = encoding_name ? QString::fromUtf8(encoding_name).toUpper()
                                  : QString::fromUtf8(gst_structure_get_name(s));

    qDebug() << "[RTSP-SRC] Detected codec:" << codec;
    self->setCodecAndEmit(codec);
    gst_caps_unref(caps);
}

void RtspViewer::stop()
{
    BaseViewer::stop();
}
