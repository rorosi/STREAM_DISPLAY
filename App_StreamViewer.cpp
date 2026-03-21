#include "App_StreamViewer.h"
#include <QDebug>

StreamViewer::StreamViewer(QObject *parent)
    : BaseViewer(parent)
{
}

StreamViewer::~StreamViewer()
{
    stop();
}

bool StreamViewer::start(const QString &uri)
{
    stop();
    currentUri = uri.trimmed();

    qDebug() << "[STREAM] URI =" << currentUri;

    if (uri.startsWith("rtsp://", Qt::CaseInsensitive)) {
        qDebug() << "[STREAM] RTSP mode selected";
        auto *rtsp = new RtspViewer(this);
        rtsp->setLatency(rtspLatencyMs);
        activeViewer = rtsp;
    }
    else if (uri.startsWith("rtp://", Qt::CaseInsensitive)) {
        qDebug() << "[STREAM] RTP mode selected";
        activeViewer = new RtpViewer(this);
    }
    else {
        emit errorOccurred("지원되지 않는 URI 형식: " + uri);
        return false;
    }

    connectViewer(activeViewer);

    if (!qobject_cast<BaseViewer*>(activeViewer)->start(uri)) {
        emit errorOccurred("스트림 시작 실패: " + uri);
        stop();
        return false;
    }

    return true;
}

void StreamViewer::stop()
{
    if (activeViewer) {
        auto *base = qobject_cast<BaseViewer*>(activeViewer);
        if (base)
            base->stop();

        delete activeViewer;
        activeViewer = nullptr;
    }

    BaseViewer::stop();
}

void StreamViewer::connectViewer(QObject *viewerObj)
{
    if (!viewerObj)
        return;

    auto *base = qobject_cast<BaseViewer*>(viewerObj);
    if (!base)
        return;

    connect(base, &BaseViewer::newFrame, this, [this](const QImage &img) {
        lastFrame = img;
        emit newFrame(img);
    });

    connect(base, &BaseViewer::statsUpdated,
            this, &StreamViewer::statsUpdated);
}

// =====================================================
// 🔹 Snapshot 저장
// =====================================================
bool StreamViewer::saveSnapshot(const QString &path)
{
    if (activeViewer) {
        auto *base = qobject_cast<BaseViewer*>(activeViewer);
        if (base && !base->lastFrame.isNull()) {
            if (base->lastFrame.save(path)) {
                qDebug() << "[SNAPSHOT] Saved via activeViewer:" << path;
                return true;
            }
        }
    }

    if (!lastFrame.isNull()) {
        if (lastFrame.save(path)) {
            qDebug() << "[SNAPSHOT] Saved via StreamViewer:" << path;
            return true;
        }
    }

    qDebug() << "[SNAPSHOT] No frame available to save";
    return false;
}

// =====================================================
// 🔹 Record 시작
// =====================================================
bool StreamViewer::startRecord(const QString &path, const RecordConfig &cfg)
{
    if (recording) {
        qDebug() << "[RECORD] Already recording!";
        return false;
    }

    if (lastFrame.isNull()) {
        qDebug() << "[RECORD] No frame to determine size.";
        return false;
    }

    QSize recordSize = lastFrame.size();

    // fourcc 매핑
    int fourcc;
    if (cfg.codec == "mp4v")
        fourcc = cv::VideoWriter::fourcc('m','p','4','v');
    else if (cfg.codec == "XVID")
        fourcc = cv::VideoWriter::fourcc('X','V','I','D');
    else
        fourcc = cv::VideoWriter::fourcc('a','v','c','1');  // 기본값 H.264

    writer.open(
        path.toStdString(),
        fourcc,
        cfg.fps,
        cv::Size(recordSize.width(), recordSize.height()),
        true
    );

    if (!writer.isOpened()) {
        qDebug() << "[RECORD] Failed to open file:" << path
                 << "codec:" << cfg.codec << "fps:" << cfg.fps;
        return false;
    }

    recording = true;
    qDebug() << "[RECORD] Started:" << path
             << "| codec:" << cfg.codec
             << "| bitrate:" << cfg.bitrate << "kbps"
             << "| fps:" << cfg.fps;

    recordConn = connect(this, &StreamViewer::newFrame, this, [this](const QImage &img) {
        if (!recording || img.isNull()) return;
        if (img.width() <= 0 || img.height() <= 0) return;

        QImage rgb = img.convertToFormat(QImage::Format_RGB888);
        cv::Mat frame(rgb.height(), rgb.width(), CV_8UC3,
                      (void*)rgb.bits(), rgb.bytesPerLine());

        cv::Mat bgr;
        cv::cvtColor(frame, bgr, cv::COLOR_RGB2BGR);
        writer.write(bgr);
    });

    return true;
}

// =====================================================
// 🔹 Record 중지
// =====================================================
void StreamViewer::stopRecord()
{
    if (!recording)
        return;

    recording = false;
    disconnect(recordConn);
    writer.release();
    qDebug() << "[RECORD] Stopped.";
}
