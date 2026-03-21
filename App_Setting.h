#pragma once
#include <QDialog>

namespace Ui { class DlgSettings; }

struct RecordConfig {
    QString codec    = "avc1";   // avc1=H.264 / mp4v=MPEG-4 / XVID
    int     bitrate  = 4000;     // kbps
    double  fps      = 30.0;
};

class DlgSettings : public QDialog
{
    Q_OBJECT
public:
    explicit DlgSettings(QWidget *parent = nullptr);
    ~DlgSettings();

    // 스트림
    QString uri() const;

    // RTSP
    int rtspLatency() const;

    // 녹화
    RecordConfig recordConfig() const;

    // 설정 창 열지 않고 저장된 녹화 설정만 읽기
    static RecordConfig savedRecordConfig();

protected:
    void accept() override;   // 확인 클릭 시 저장 후 닫기

private:
    void loadSettings();
    void saveSettings();

    Ui::DlgSettings *ui;
};
