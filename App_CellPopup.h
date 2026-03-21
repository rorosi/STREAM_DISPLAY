#pragma once
#include <QDialog>
#include <QLabel>
#include <QImage>
#include "App_StreamViewer.h"

class CellPopup : public QDialog
{
    Q_OBJECT
public:
    explicit CellPopup(StreamViewer *viewer, const QString &uri,
                       QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *e) override;

private slots:
    void onNewFrame(const QImage &img);

private:
    void renderFrame();

    QLabel  *videoLabel;
    QImage   currentFrame;
};
