QT       += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++11

SOURCES += \
    App_About.cpp \
    App_BaseViewer.cpp \
    App_StreamCell.cpp \
    App_CellPopup.cpp \
    App_Display.cpp \
    App_LatencyAnalyzer.cpp \
    App_RtpViewer.cpp \
    App_RtspViewer.cpp \
    App_Setting.cpp \
    App_StreamViewer.cpp \
    App_VideoLabel.cpp \
    main.cpp

HEADERS += \
    App_About.h \
    App_BaseViewer.h \
    App_StreamCell.h \
    App_CellPopup.h \
    App_Display.h \
    App_LatencyAnalyzer.h \
    App_RtpViewer.h \
    App_RtspViewer.h \
    App_Setting.h \
    App_StreamViewer.h \
    App_Version.h \
    App_VideoLabel.h

FORMS += \
    App_About.ui \
    App_Display.ui \
    App_Setting.ui

RESOURCES += resources.qrc

# -------------------------
# 🔹 GStreamer
# -------------------------
INCLUDEPATH += /usr/include/gstreamer-1.0
INCLUDEPATH += /usr/include/glib-2.0
INCLUDEPATH += /usr/lib/x86_64-linux-gnu/glib-2.0/include
LIBS += -lgstreamer-1.0 -lgstbase-1.0 -lgstapp-1.0 -lgstvideo-1.0 -lglib-2.0 -lgobject-2.0

# -------------------------
# 🔹 OpenCV
# -------------------------
INCLUDEPATH += /usr/include/opencv4
LIBS += -lopencv_core -lopencv_imgproc -lopencv_imgcodecs -lopencv_videoio -lopencv_highgui

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
