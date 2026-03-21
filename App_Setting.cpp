#include "App_Setting.h"
#include "ui_App_Setting.h"
#include <QSettings>

static const QString ORG  = "StreamDisplay";
static const QString APP  = "StreamDisplay";

DlgSettings::DlgSettings(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DlgSettings)
{
    ui->setupUi(this);
    loadSettings();

    connect(ui->btnOk,     &QPushButton::clicked, this, &DlgSettings::accept);
    connect(ui->btnCancel, &QPushButton::clicked, this, &DlgSettings::reject);
}

DlgSettings::~DlgSettings()
{
    delete ui;
}

// =====================================================
// 🔹 설정 불러오기 (QSettings → UI)
// =====================================================
void DlgSettings::loadSettings()
{
    QSettings s(ORG, APP);

    ui->editUri->setText(s.value("stream/uri", "").toString());
    ui->spinRtspLatency->setValue(s.value("rtsp/latencyMs", 200).toInt());

    // 녹화
    ui->comboCodec->setCurrentIndex(s.value("record/codecIndex", 0).toInt());
    ui->spinBitrate->setValue(s.value("record/bitrate", 4000).toInt());
    ui->spinFps->setValue(s.value("record/fps", 30.0).toDouble());
}

// =====================================================
// 🔹 설정 저장 (UI → QSettings)
// =====================================================
void DlgSettings::saveSettings()
{
    QSettings s(ORG, APP);

    s.setValue("stream/uri",       ui->editUri->text().trimmed());
    s.setValue("rtsp/latencyMs",   ui->spinRtspLatency->value());

    s.setValue("record/codecIndex", ui->comboCodec->currentIndex());
    s.setValue("record/bitrate",    ui->spinBitrate->value());
    s.setValue("record/fps",        ui->spinFps->value());
}

// =====================================================
// 🔹 확인 클릭 시 저장 후 닫기
// =====================================================
void DlgSettings::accept()
{
    saveSettings();
    QDialog::accept();
}

// =====================================================
// 🔹 Getters
// =====================================================
QString DlgSettings::uri() const
{
    return ui->editUri->text().trimmed();
}

int DlgSettings::rtspLatency() const
{
    return ui->spinRtspLatency->value();
}

RecordConfig DlgSettings::savedRecordConfig()
{
    static const QStringList codecMap = { "avc1", "mp4v", "XVID" };
    QSettings s(ORG, APP);

    RecordConfig cfg;
    int idx   = s.value("record/codecIndex", 0).toInt();
    cfg.codec   = (idx >= 0 && idx < codecMap.size()) ? codecMap[idx] : "avc1";
    cfg.bitrate = s.value("record/bitrate", 4000).toInt();
    cfg.fps     = s.value("record/fps", 30.0).toDouble();
    return cfg;
}

RecordConfig DlgSettings::recordConfig() const
{
    static const QStringList codecMap = { "avc1", "mp4v", "XVID" };

    RecordConfig cfg;
    int idx = ui->comboCodec->currentIndex();
    cfg.codec   = (idx >= 0 && idx < codecMap.size()) ? codecMap[idx] : "avc1";
    cfg.bitrate = ui->spinBitrate->value();
    cfg.fps     = ui->spinFps->value();
    return cfg;
}
