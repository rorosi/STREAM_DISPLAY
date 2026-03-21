#include "ui_App_Display.h"
#include "App_Display.h"
#include "App_Setting.h"
#include "App_About.h"

#include <QMessageBox>
#include <QDebug>
#include <QResizeEvent>
#include <QMouseEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow),
      viewer(new StreamViewer(this)),
      singleClickTimer(new QTimer(this))
{
    ui->setupUi(this);

    // 🔹 VideoLabel에 viewer 연결
    ui->videoLabel->setViewer(viewer);
    ui->videoLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->videoLabel->setScaledContents(false); // 비율 유지 (true면 강제 늘림)

    // 🔹 설정 버튼
    connect(ui->actionSettings, &QAction::triggered,
            this, &MainWindow::onSettingsClicked);

    // 🔹 About 버튼
    connect(ui->actionHelp, &QAction::triggered,
            this, &MainWindow::onAboutClicked);

    // 🔹 스트림 연결 (GStreamer 콜백 스레드 → UI 스레드: 반드시 QueuedConnection)
    connect(viewer, &StreamViewer::newFrame,
            this, &MainWindow::onNewFrame,
            Qt::QueuedConnection);
    connect(viewer, &StreamViewer::statsUpdated,
            this, &MainWindow::updateStats,
            Qt::QueuedConnection);

    // 🔹 Single 탭 videoLabel 클릭 → 팝업
    singleClickTimer->setSingleShot(true);
    connect(singleClickTimer, &QTimer::timeout, this, [this]() {
        if (activePopup) {
            activePopup->raise();
            activePopup->activateWindow();
            return;
        }
        QString uri = ui->labelUri->text();
        activePopup = new CellPopup(viewer, (uri == "--" || uri.isEmpty()) ? "" : uri, this);
        activePopup->setAttribute(Qt::WA_DeleteOnClose);
        activePopup->show();
    });
    connect(ui->videoLabel, &VideoLabel::clicked, this, [this]() {
        singleClickTimer->start(250);
    });
    connect(ui->videoLabel, &VideoLabel::doubleClicked, this, [this]() {
        singleClickTimer->stop();
    });
    ui->videoLabel->setCursor(Qt::PointingHandCursor);

    // 🔹 멀티스트림 셀 초기화 (더블클릭으로 URI 입력)
    cells[0] = new StreamCell(0, ui->cellVideo0, ui->cellUri0, ui->cellFps0, ui->cellStatus0, this);
    cells[1] = new StreamCell(1, ui->cellVideo1, ui->cellUri1, ui->cellFps1, ui->cellStatus1, this);
    cells[2] = new StreamCell(2, ui->cellVideo2, ui->cellUri2, ui->cellFps2, ui->cellStatus2, this);
    cells[3] = new StreamCell(3, ui->cellVideo3, ui->cellUri3, ui->cellFps3, ui->cellStatus3, this);

    for (auto *cell : cells)
        cell->restoreUri();
}

MainWindow::~MainWindow()
{
    // viewer는 this를 parent로 생성했으므로 Qt가 자동 삭제 — delete 중복 호출 불필요
    viewer->stop();
    delete ui;
}

// =====================================================
// 🔹 프레임 수신
// =====================================================
void MainWindow::onNewFrame(const QImage &img)
{
    currentFrame = img;

    updateVideoFrame();
}

// =====================================================
// 🔹 화면 표시 (영상 스케일 조정)
// =====================================================
void MainWindow::updateVideoFrame()
{
    if (currentFrame.isNull())
        return;

    ui->videoLabel->setPixmap(
        QPixmap::fromImage(currentFrame)
            .scaled(ui->videoLabel->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation)
    );
}

// =====================================================
// 🔹 창 크기 변경 시 즉시 리스케일
// =====================================================
void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateVideoFrame();
}

// =====================================================
// 🔹 통계 업데이트
// =====================================================
void MainWindow::updateStats(const StreamStats &s)
{
    if (!s.status.isEmpty()) {
        QString color = (s.status == "Connected") ? "green" : "gray";
        ui->labelStatus->setStyleSheet(QString("color: %1; font-weight: bold;").arg(color));
        ui->labelStatus->setText(s.status);
    }

    if (s.fps > 0)
        ui->labelFps->setText(QString::number(s.fps, 'f', 1));

    if (s.resW > 0 && s.resH > 0)
        ui->labelRes->setText(QString("%1x%2").arg(s.resW).arg(s.resH));

    if (!s.codec.isEmpty())
        ui->labelCodec->setText(s.codec);

    // 🔹 latency는 유지하되, 0이면 숨기기
    ui->labelDecLatency->setText(
        s.latencyDec > 0 ? QString::number(s.latencyDec, 'f', 2) + " ms" : "-");
    ui->labelDispLatency->setText(
        s.latencyDisp > 0 ? QString::number(s.latencyDisp, 'f', 2) + " ms" : "-");
}

// =====================================================
// 🔹 설정 창 열기
// =====================================================
void MainWindow::onSettingsClicked()
{
    DlgSettings dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        QString newUri = dlg.uri().trimmed();
        if (!newUri.isEmpty()) {
            viewer->stop();
            viewer->setRtspLatency(dlg.rtspLatency());
            if (viewer->start(newUri)) {
                ui->labelUri->setText(newUri);
                qDebug() << "[STREAM] New URI applied:" << newUri
                         << "| RTSP latency:" << dlg.rtspLatency() << "ms";
            } else {
                QMessageBox::warning(this, "Stream Error",
                                     "스트림을 열 수 없습니다.\nURI: " + newUri);
            }
        }
    }
}


// =====================================================
// 🔹 Help 클릭 시 About Dialog 표시
// =====================================================
void MainWindow::onAboutClicked()
{
    AboutDialog dlg(this);
    dlg.exec();
}


// =====================================================
// 🔹 📸 Snapshot 클릭 시
// =====================================================
void MainWindow::on_btnSnapshot_clicked()
{
    if (!viewer)
        return;

    // ⚠️ 현재 프레임이 없는 경우 (Disconnected or 초기 상태)
    if (viewer->lastFrame.isNull()) {
        QMessageBox::warning(this, "Snapshot", "저장할 프레임이 없습니다.\n(영상이 표시된 후 다시 시도하세요)");
        return;
    }

    QString defaultName = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".png";
    QString savePath = QFileDialog::getSaveFileName(
        this, "스냅샷 저장", defaultName, "Image Files (*.png *.jpg)");

    if (savePath.isEmpty())
        return;

    if (viewer->saveSnapshot(savePath)) {
        QMessageBox::information(this, "Snapshot", "저장 완료: " + savePath);
    } else {
        QMessageBox::warning(this, "Snapshot", "프레임 저장에 실패했습니다.");
    }
}


// =====================================================
// 🔹 🔴 Record 클릭 시
// =====================================================
void MainWindow::on_btnRecord_clicked()
{
    if (!viewer)
        return;

    // 🎞 영상 프레임이 아직 없는 경우 차단
    if (viewer->lastFrame.isNull()) {
        QMessageBox::warning(this, "Recording",
                             "녹화를 시작할 수 없습니다.\n(영상이 표시된 후 다시 시도하세요)");
        return;
    }

    if (!viewer->isRecording()) {
        // 📁 기본 파일명: record_YYYYMMDD_HHMMSS.mp4
        QString defaultName =
            "record_" + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss") + ".mp4";

        QString path = QFileDialog::getSaveFileName(
            this, "녹화 파일 저장", defaultName, "Video Files (*.mp4)");

        if (!path.isEmpty()) {
            if (viewer->startRecord(path, DlgSettings::savedRecordConfig())) {
                QMessageBox::information(this, "Recording",
                                         "녹화를 시작했습니다.\n파일: " + path);
                ui->btnRecord->setText("🔴 Stop");
            } else {
                QMessageBox::warning(this, "Recording", "녹화 시작에 실패했습니다.");
            }
        }
    } else {
        viewer->stopRecord();
        QMessageBox::information(this, "Recording", "녹화를 종료했습니다.");
        ui->btnRecord->setText("🔴 Record");
    }
}


