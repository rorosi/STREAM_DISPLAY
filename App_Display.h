#pragma once

#include <QMainWindow>
#include <QImage>
#include <QFileDialog>
#include <QDateTime>

#include "App_StreamViewer.h"
#include "App_BaseViewer.h"
#include "App_StreamCell.h"
#include "App_CellPopup.h"
#include <QTimer>
#include <QPointer>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    // UI 메뉴 및 버튼 처리
    void onSettingsClicked();
    void onAboutClicked();
    void on_btnSnapshot_clicked();
    void on_btnRecord_clicked();

    // 스트림 프레임 수신
    void onNewFrame(const QImage &img);

    // QLabel 렌더링 수행 (display latency 측정)
    void updateVideoFrame();

    // FPS, Resolution, Decode latency 업데이트
    void updateStats(const StreamStats &stats);

private:
    Ui::MainWindow *ui;
    StreamViewer *viewer;
    StreamCell   *cells[4];
    QTimer       *singleClickTimer;

    QImage currentFrame;   // UI 렌더링용 프레임
    QPointer<CellPopup> activePopup;
};

