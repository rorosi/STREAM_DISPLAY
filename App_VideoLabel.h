#pragma once
#include <QLabel>
#include <QPaintEvent>
#include <QMouseEvent>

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
    void clicked();
    void doubleClicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *e) override        { e->accept(); }
    void mouseReleaseEvent(QMouseEvent *) override      { emit clicked(); }
    void mouseDoubleClickEvent(QMouseEvent *) override  { emit doubleClicked(); }

private:
    QImage currentFrame;
    BaseViewer *viewer = nullptr;
};
