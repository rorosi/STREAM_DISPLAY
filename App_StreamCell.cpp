#include "App_StreamCell.h"
#include "App_CellPopup.h"
#include <QInputDialog>
#include <QMouseEvent>
#include <QSettings>
#include <QDebug>

StreamCell::StreamCell(int index, QLabel *video, QLabel *uri,
                       QLabel *fps,   QLabel *status,
                       QObject *parent)
    : QObject(parent)
    , cellIndex(index)
    , viewer(new StreamViewer(qobject_cast<QWidget*>(parent)))
    , clickTimer(new QTimer(qobject_cast<QWidget*>(parent)))
    , videoLbl(video)
    , uriLbl(uri)
    , fpsLbl(fps)
    , statusLbl(status)
{
    // 단일 클릭 → 팝업 / 더블클릭 → URI 입력
    videoLbl->installEventFilter(this);
    videoLbl->setCursor(Qt::PointingHandCursor);

    // 단일/더블 클릭 구분용 타이머 (250ms)
    clickTimer->setSingleShot(true);
    connect(clickTimer, &QTimer::timeout, this, &StreamCell::openPopup);

    connect(viewer, &StreamViewer::newFrame,
            this, &StreamCell::onNewFrame);

    connect(viewer, &StreamViewer::statsUpdated,
            this, &StreamCell::onStatsUpdated);

    setStatusDot(false);
}

StreamCell::~StreamCell()
{
    viewer->stop();
}

// =====================================================
// 🔹 더블클릭 → URI 입력 프롬프트
// =====================================================
bool StreamCell::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == videoLbl) {
        if (event->type() == QEvent::MouseButtonPress) {
            // QLabel은 기본적으로 마우스 이벤트를 무시하므로 accept 처리
            static_cast<QMouseEvent*>(event)->accept();
            return true;
        }
        if (event->type() == QEvent::MouseButtonRelease) {
            clickTimer->start(250);
            return true;
        }
        if (event->type() == QEvent::MouseButtonDblClick) {
            clickTimer->stop();
            promptUri();
            return true;
        }
    }
    return QObject::eventFilter(obj, event);
}

void StreamCell::promptUri()
{
    QString current = uriLbl->text().startsWith("URI:") ?
                      uriLbl->text().mid(5).trimmed() : "";

    QString uri = QInputDialog::getText(
        nullptr, "스트림 주소 입력", "URI:",
        QLineEdit::Normal, current);

    if (!uri.trimmed().isEmpty())
        startStream(uri.trimmed());
}

// =====================================================
// 🔹 스트림 시작 / 중지
// =====================================================
void StreamCell::startStream(const QString &uri)
{
    viewer->stop();

    QSettings s("StreamDisplay", "StreamDisplay");
    viewer->setRtspLatency(s.value("rtsp/latencyMs", 200).toInt());

    if (viewer->start(uri)) {
        currentUri = uri;
        uriLbl->setText("URI: " + uri);
        QSettings("StreamDisplay", "StreamDisplay")
            .setValue(QString("multi/cell%1/uri").arg(cellIndex), uri);
        qDebug() << "[CELL] Started:" << uri;
    } else {
        uriLbl->setText("URI: 연결 실패");
        qDebug() << "[CELL] Failed:" << uri;
    }
}

void StreamCell::openPopup()
{
    if (activePopup) {
        activePopup->raise();
        activePopup->activateWindow();
        return;
    }
    activePopup = new CellPopup(viewer, currentUri,
                                qobject_cast<QWidget*>(parent()));
    activePopup->setAttribute(Qt::WA_DeleteOnClose);
    activePopup->show();
}

void StreamCell::stopStream()
{
    viewer->stop();
    videoLbl->clear();
    videoLbl->setText("No Signal");
    uriLbl->setText("URI: --");
    fpsLbl->setText("-- fps");
    setStatusDot(false);
    currentUri.clear();
    QSettings("StreamDisplay", "StreamDisplay")
        .remove(QString("multi/cell%1/uri").arg(cellIndex));
}

void StreamCell::restoreUri()
{
    QString uri = QSettings("StreamDisplay", "StreamDisplay")
                      .value(QString("multi/cell%1/uri").arg(cellIndex)).toString();
    if (!uri.isEmpty())
        startStream(uri);
}

// =====================================================
// 🔹 프레임 수신 → 셀에 표시
// =====================================================
void StreamCell::onNewFrame(const QImage &img)
{
    if (img.isNull()) return;

    videoLbl->setPixmap(
        QPixmap::fromImage(img).scaled(
            videoLbl->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation)
    );
}

// =====================================================
// 🔹 통계 업데이트
// =====================================================
void StreamCell::onStatsUpdated(const StreamStats &s)
{
    if (s.fps > 0)
        fpsLbl->setText(QString::number(s.fps, 'f', 1) + " fps");

    if (!s.status.isEmpty())
        setStatusDot(s.status == "Connected");
}

// =====================================================
// 🔹 상태 인디케이터 색상
// =====================================================
void StreamCell::setStatusDot(bool connected)
{
    statusLbl->setStyleSheet(
        connected ? "color: limegreen; font-size: 10pt;"
                  : "color: gray;      font-size: 10pt;");
}
