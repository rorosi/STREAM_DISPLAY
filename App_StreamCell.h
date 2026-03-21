#pragma once
#include <QObject>
#include <QLabel>
#include <QTimer>
#include <QPointer>
#include "App_StreamViewer.h"
#include "App_CellPopup.h"

class StreamCell : public QObject
{
    Q_OBJECT
public:
    explicit StreamCell(QLabel *video, QLabel *uri,
                        QLabel *fps,   QLabel *status,
                        QObject *parent = nullptr);
    ~StreamCell();

    void startStream(const QString &uri);
    void stopStream();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onNewFrame(const QImage &img);
    void onStatsUpdated(const StreamStats &s);

private:
    void promptUri();
    void openPopup();
    void setStatusDot(bool connected);

    StreamViewer        *viewer;
    QTimer              *clickTimer;
    QLabel              *videoLbl;
    QLabel              *uriLbl;
    QLabel              *fpsLbl;
    QLabel              *statusLbl;
    QString              currentUri;
    QPointer<CellPopup>  activePopup;
};
