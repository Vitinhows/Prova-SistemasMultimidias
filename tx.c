#include <gst/gst.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    const char *host = (argc > 1) ? argv[1] : "127.0.0.1";
    int port         = (argc > 2) ? atoi(argv[2]) : 5000;
    int bitrate_kbps = (argc > 3) ? atoi(argv[3]) : 1500;
    int width        = (argc > 4) ? atoi(argv[4]) : 1280;
    int height       = (width * 9) / 16;

    gchar *pipeline_str = g_strdup_printf(
        "videotestsrc is-live=true ! "
        "video/x-raw,width=%d,height=%d,framerate=30/1 ! "
        "tee name=t "
        "t. ! queue ! videoconvert ! autovideosink sync=false "
        "t. ! queue ! videoconvert ! x264enc bitrate=%d tune=zerolatency speed-preset=ultrafast ! "
        "h264parse ! rtph264pay config-interval=1 pt=96 ! "
        "udpsink host=%s port=%d sync=false",
        width, height, bitrate_kbps, host, port
    );

    GError *err = NULL;
    GstElement *pipeline = gst_parse_launch(pipeline_str, &err);
    g_free(pipeline_str);

    if (!pipeline || err) {
        g_printerr("Erro ao criar pipeline TX: %s\n", err ? err->message : "desconhecido");
        g_clear_error(&err);
        return 1;
    }

    g_print("Transmitindo para %s:%d (%dx%d @ %d kbps).\n",
            host, port, width, height, bitrate_kbps);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(
        bus, GST_CLOCK_TIME_NONE, GST_MESSAGE_ERROR | GST_MESSAGE_EOS
    );

    if (msg && GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError *gerr = NULL;
        gchar *dbg = NULL;
        gst_message_parse_error(msg, &gerr, &dbg);
        g_printerr("Erro em execução: %s\n", gerr->message);
        g_error_free(gerr);
        g_free(dbg);
    }

    if (msg) gst_message_unref(msg);
    gst_object_unref(bus);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    return 0;
}