#include "App_VideoLabel.h"
#include "App_BaseViewer.h"
#include <QPainter>

VideoLabel::VideoLabel(QWidget *parent)
    : QLabel(parent)
{
    setStyleSheet("background-color: black;");
    setScaledContents(false);   // 강제 스트레칭 금지
}

void VideoLabel::setViewer(BaseViewer *v)
{
    viewer = v;
}

void VideoLabel::setFrame(const QImage &img)
{
    currentFrame = img;
    update();            // repaint 요청 → paintEvent() 호출됨
}

void VideoLabel::paintEvent(QPaintEvent *event)
{
    // 📌 1) 화면 표시 직전 latency 입력 (BaseViewer에 있음)
    if (viewer)
        viewer->latency()->markDisplayInput();

    // 📌 2) 현재 이미지 그리기
    if (!currentFrame.isNull()) {
        QPixmap p = QPixmap::fromImage(currentFrame)
                        .scaled(size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
        setPixmap(p);
    }

    QLabel::paintEvent(event);

    // 📌 3) 그리고 난 후 — Display latency 출력 시점
    if (viewer)
        viewer->latency()->markDisplayOutput();

    // 📌 4) MainWindow에 "그려졌다" 신호 보내기
    emit framePainted();
}
