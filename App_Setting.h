#pragma once
#include <QDialog>

namespace Ui { class DlgSettings; }

class DlgSettings : public QDialog
{
    Q_OBJECT
public:
    explicit DlgSettings(QWidget *parent = nullptr);
    ~DlgSettings();

    QString uri() const;

private:
    Ui::DlgSettings *ui;
};
