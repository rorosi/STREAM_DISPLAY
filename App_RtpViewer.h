#pragma once
#include "App_BaseViewer.h"

class RtpViewer : public BaseViewer {
    Q_OBJECT
public:
    explicit RtpViewer(QObject *parent = nullptr);
    bool start(const QString &uri) override;
    void stop() override;

private:
    QString codecFromUri(const QString &uri) const;
};
