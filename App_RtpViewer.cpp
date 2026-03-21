#include "App_RtpViewer.h"
#include <QDebug>
#include <QRegularExpression>
#include <gst/video/video.h>

RtpViewer::RtpViewer(QObject *parent)
    : BaseViewer(parent)
{
}

bool RtpViewer::start(const QString &uri)
{
    stop();

    qDebug() << "[STREAM] RTP mode selected";
    qDebug() << "[STREAM] New URI applied:" << uri;

    QString codec = codecFromUri(uri);
    QString host = "127.0.0.1";
    int port = 5000;

    // host:port 파싱
    QRegularExpression re(R"(rtp://([\w\.\-]+):(\d+))");
    auto match = re.match(uri);
    if (match.hasMatch()) {
        host = match.captured(1);
        bool ok = false;
        port = match.captured(2).toInt(&ok);
        if (!ok || port <= 0 || port > 65535) {
            emit errorOccurred(QString("Invalid port number: %1").arg(match.captured(2)));
            return false;
        }
    }

    QString capsStr;
    QString depay;

    if (codec == "H264") {
        capsStr = "application/x-rtp, media=video, encoding-name=H264, payload=96, clock-rate=90000";
        depay = "rtph264depay";
    } else if (codec == "H265") {
        capsStr = "application/x-rtp, media=video, encoding-name=H265, payload=96, clock-rate=90000";
        depay = "rtph265depay";
    } else if (codec == "JPEG") {
        capsStr = "application/x-rtp, media=video, encoding-name=JPEG, payload=26, clock-rate=90000";
        depay = "rtpjpegdepay";
    } else {
        emit errorOccurred("지원되지 않는 RTP codec: " + codec);
        return false;
    }

    QString desc = QString(
        "udpsrc address=%1 port=%2 caps=\"%3\" ! "
        "%4 ! decodebin name=decoder ! "
        "videoconvert ! video/x-raw,format=RGB ! "
        "appsink name=appsink emit-signals=true sync=false"
    ).arg(host).arg(port).arg(capsStr).arg(depay);

    qDebug() << "[PIPELINE]" << desc;

    GError *err = nullptr;
    pipeline = gst_parse_launch(desc.toUtf8().constData(), &err);
    if (!pipeline || err) {
        emit errorOccurred(err ? QString::fromUtf8(err->message) : "Pipeline creation failed");
        if (err) g_error_free(err);
        if (pipeline) {
            gst_object_unref(pipeline);
            pipeline = nullptr;
        }
        return false;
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

    qDebug() << "[RTP-SRC] Detected codec:" << codec;
    setCodecAndEmit(codec);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    return true;
}

void RtpViewer::stop()
{
    BaseViewer::stop();
}

// =====================================================
// 🔹 URI 내 codec 파싱 (e.g. rtp://127.0.0.1:5000?h265)
// =====================================================
QString RtpViewer::codecFromUri(const QString &uri) const
{
    if (uri.contains("h265", Qt::CaseInsensitive))
        return "H265";
    if (uri.contains("h264", Qt::CaseInsensitive))
        return "H264";
    if (uri.contains("jpeg", Qt::CaseInsensitive) || uri.contains("mjpeg", Qt::CaseInsensitive))
        return "JPEG";
    return "UNKNOWN";
}
