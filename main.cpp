#include "App_Display.h"
#include <QApplication>
#include <QFontDatabase>
#include <gst/gst.h>

int main(int argc, char *argv[])
{
    // ✅ GStreamer 초기화
    gst_init(&argc, &argv);

    QApplication a(argc, argv);

    a.setStyle("Fusion");

    // 리소스에서 폰트 로드
    int id = QFontDatabase::addApplicationFont(":/fonts/UbuntuSans-Bold.ttf");
    if (id >= 0) {
        QStringList families = QFontDatabase::applicationFontFamilies(id);
        if (!families.isEmpty()) {
            QFont font(families.first(), 10);
            a.setFont(font);
        }
    }

    a.setStyleSheet(R"(
        QWidget {
            background-color: #fafafa;
            color: #202020;
            font-size: 10pt;
        }

        QPushButton {
            background-color: #ffffff;
            color: #202020;
            border: 1px solid #cccccc;
            border-radius: 6px;
            padding: 6px 12px;
        }
        QPushButton:hover {
            background-color: #e6f0ff;
            border: 1px solid #99c2ff;
        }
        QPushButton:pressed {
            background-color: #cce0ff;
        }
        QPushButton:disabled {
            background-color: #e0e0e0;
            color: #a0a0a0;
            border: 1px solid #cccccc;
        }

        QGroupBox {
            border: 1px solid #cccccc;
            border-radius: 4px;
            margin-top: 6px;
            font-weight: bold;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 3px 0 3px;
        }
        QGroupBox:disabled {
            color: #999999;
            border: 1px solid #dddddd;
        }

        QLabel {
            color: #303030;
            font-size: 10pt;
        }
        QLabel:disabled {
            color: #aaaaaa;
        }
    )");

    MainWindow w;
    w.show();
    return a.exec();
}
