#pragma once
#include "App_BaseViewer.h"
#include <gst/gst.h>

class RtspViewer : public BaseViewer
{
    Q_OBJECT

public:
    explicit RtspViewer(QObject *parent = nullptr);
    bool start(const QString &uri) override;
    void stop() override;

    void setLatency(int ms) { latencyMs = ms; }

private:
    static void onSrcPadAdded(GstElement *src, GstPad *pad, gpointer user_data);

    int latencyMs = 200;
};
