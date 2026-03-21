#include "App_CellPopup.h"
#include <QVBoxLayout>
#include <QResizeEvent>

CellPopup::CellPopup(StreamViewer *viewer, const QString &uri, QWidget *parent)
    : QDialog(parent, Qt::Window)
{
    setWindowTitle(uri.isEmpty() ? "Stream" : uri);
    resize(800, 600);
    setMinimumSize(320, 240);

    videoLabel = new QLabel(this);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setStyleSheet("background-color: black;");
    videoLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(videoLabel);

    // 기존 viewer의 프레임 신호에만 연결 — viewer 소유권은 StreamCell이 가짐
    connect(viewer, &StreamViewer::newFrame,
            this, &CellPopup::onNewFrame);
}

void CellPopup::onNewFrame(const QImage &img)
{
    if (img.isNull()) return;
    currentFrame = img;
    renderFrame();
}

void CellPopup::resizeEvent(QResizeEvent *e)
{
    QDialog::resizeEvent(e);
    renderFrame();
}

void CellPopup::renderFrame()
{
    if (currentFrame.isNull()) return;

    videoLabel->setPixmap(
        QPixmap::fromImage(currentFrame).scaled(
            videoLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation)
    );
}
