#include <gst/gst.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

static GMainLoop *loop = NULL;
static GstElement *pipeline = NULL;

static void on_sigint(int signum) {
    (void)signum;
    g_print("\nEncerrando gravacao\n");
    if (pipeline) {
        gst_element_send_event(pipeline, gst_event_new_eos());
    }
}

static gboolean on_bus_message(GstBus *bus, GstMessage *msg, gpointer user_data) {
    (void)bus;
    (void)user_data;
    switch (GST_MESSAGE_TYPE(msg)) {
        case GST_MESSAGE_EOS:
            g_print("EOS recebido. Arquivo salvo com sucesso.\n");
            if (loop) g_main_loop_quit(loop);
            break;
        case GST_MESSAGE_ERROR: {
            GError *err = NULL;
            gchar *dbg = NULL;
            gst_message_parse_error(msg, &err, &dbg);
            g_printerr("Erro RX: %s\n", err->message);
            g_error_free(err);
            g_free(dbg);
            if (loop) g_main_loop_quit(loop);
            break;
        }
        default:
            break;
    }
    return TRUE;
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    int port            = (argc > 1) ? atoi(argv[1]) : 5000;
    const char *out_file = (argc > 2) ? argv[2] : "captura.mp4";

    gchar *pipeline_str = g_strdup_printf(
        "udpsrc port=%d caps=\"application/x-rtp,media=video,encoding-name=H264,payload=96\" ! "
        "rtph264depay ! h264parse ! tee name=t "
        "t. ! queue ! avdec_h264 ! videoconvert ! autovideosink sync=false "
        "t. ! queue ! mp4mux ! filesink location=\"%s\"",
        port, out_file
    );

    GError *err = NULL;
    pipeline = gst_parse_launch(pipeline_str, &err);
    g_free(pipeline_str);

    if (!pipeline || err) {
        g_printerr("Erro ao criar pipeline RX: %s\n", err ? err->message : "desconhecido");
        g_clear_error(&err);
        return 1;
    }

    signal(SIGINT, on_sigint);

    loop = g_main_loop_new(NULL, FALSE);
    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_add_watch(bus, on_bus_message, NULL);
    gst_object_unref(bus);

    g_print("Aguardando fluxo na porta %d. Gravando em '%s'",
            port, out_file);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_main_loop_run(loop);

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    g_main_loop_unref(loop);
    return 0;
}