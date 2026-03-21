#include "App_Setting.h"
#include "ui_App_Setting.h"

DlgSettings::DlgSettings(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DlgSettings)
{
    ui->setupUi(this);

    connect(ui->btnOk, &QPushButton::clicked, this, &DlgSettings::accept);
    connect(ui->btnCancel, &QPushButton::clicked, this, &DlgSettings::reject);
}

DlgSettings::~DlgSettings()
{
    delete ui;
}

QString DlgSettings::uri() const
{
    return ui->editUri->text().trimmed();
}
