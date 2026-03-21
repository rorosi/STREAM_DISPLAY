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
        activeViewer = new RtspViewer(this);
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

    // ✅ 프레임 신호 연결
    connect(base, &BaseViewer::newFrame, this, [this](const QImage &img) {
        lastFrame = img;        // Snapshot 저장용으로 복사
        emit newFrame(img);     // UI로 전달
    });

    // ✅ 상태 및 통계 신호 릴레이
    connect(base, &BaseViewer::statsUpdated,
            this, &StreamViewer::statsUpdated);
}

// =====================================================
// 🔹 Snapshot 저장
// =====================================================
bool StreamViewer::saveSnapshot(const QString &path)
{
    // 1️⃣ activeViewer의 최신 프레임 우선
    if (activeViewer) {
        auto *base = qobject_cast<BaseViewer*>(activeViewer);
        if (base && !base->lastFrame.isNull()) {
            if (base->lastFrame.save(path)) {
                qDebug() << "[SNAPSHOT] Saved via activeViewer:" << path;
                return true;
            }
        }
    }

    // 2️⃣ StreamViewer 내부 lastFrame 백업 사용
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
bool StreamViewer::startRecord(const QString &path, double fps)
{
    if (recording) {
        qDebug() << "[RECORD] Already recording!";
        return false;
    }

    if (lastFrame.isNull()) {
        qDebug() << "[RECORD] No frame to determine size.";
        return false;
    }

    recordSize = lastFrame.size();
    recordFps = fps;

    // 🔸 OpenCV VideoWriter 초기화
    writer.open(
        path.toStdString(),
        cv::VideoWriter::fourcc('a','v','c','1'),  // mp4 (H.264)
        recordFps,
        cv::Size(recordSize.width(), recordSize.height()),
        true
    );

    if (!writer.isOpened()) {
        qDebug() << "[RECORD] Failed to open file:" << path;
        return false;
    }

    recording = true;
    qDebug() << "[RECORD] Started:" << path;

    // 🔸 프레임 수신 연결 (recordConn에 저장하여 stopRecord에서 해제)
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
    disconnect(recordConn);   // 프레임 연결 해제 (누수 방지)
    writer.release();
    qDebug() << "[RECORD] Stopped.";
}
