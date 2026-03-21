#pragma once
#include <QLabel>
#include <QPaintEvent>

class BaseViewer;

class VideoLabel : public QLabel
{
    Q_OBJECT
public:
    explicit VideoLabel(QWidget *parent = nullptr);
    void setViewer(BaseViewer *v);
    void setFrame(const QImage &img);

signals:
    void framePainted();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QImage currentFrame;
    BaseViewer *viewer = nullptr;
};
