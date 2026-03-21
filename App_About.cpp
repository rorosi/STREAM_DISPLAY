#include "App_About.h"
#include "ui_App_About.h"
#include "App_Version.h"

AboutDialog::AboutDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::AboutDialog)
{
    ui->setupUi(this);

    ui->labelProgram->setStyleSheet("font-size: 18px; font-weight: bold;");
    ui->labelVersion->setText(QString("Version: %1").arg(APP_VERSION));
    ui->labelDescription->setText("Stream Viewer.\n\nDeveloped by rlatae123.");
    ui->labelCopyright->setText("© 2025 All rights reserved.");

    /* PNG 로드 (절대 경로)
    QPixmap pix(":/");
    if (!pix.isNull()) {
        QPixmap scaled = pix.scaled(280, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        ui->labelImage->setPixmap(scaled);
    }
    */
}

AboutDialog::~AboutDialog()
{
    delete ui;
}
