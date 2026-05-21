#include "gdk/gdk.h"
#include "glib.h"
#include "gtk/gtk.h"
#include "read.h"
#include <libxfce4panel/libxfce4panel.h>
#include <unistd.h>

typedef struct {
  XfcePanelPlugin* plugin;
  GtkWidget* event_box;
  GtkWidget* cpu;
  GtkWidget* ram;
  GtkWidget* swap;
  GtkWidget* net;
  GtkWidget* gpu;
  GtkWidget* vram;
  GtkWidget* disk;
  GtkWidget* battery;
  gint64 info_time;
} PluginData;

static void show_info(PluginData* data, gboolean show) {
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->cpu), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->ram), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->swap), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->net), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->gpu), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->vram), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->disk), show);
  gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(data->battery), show);
}

static gboolean update(gpointer raw_data) {
  PluginData* data = (PluginData*)raw_data;

  static SysLoad* sysload = NULL;
  if (sysload == NULL)
    sysload = g_new0(SysLoad, 1);
  char info[128];

  read_all(sysload);

  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->cpu),
                                sysload->cpu_load / 100.0);

  gtk_progress_bar_set_fraction(
      GTK_PROGRESS_BAR(data->ram),
      (double)(sysload->ram_total - sysload->ram_free) /
          ((double)sysload->ram_total + 0.01));
  snprintf(info, sizeof(info), "%.2f GB/%.1f GB",
           (sysload->ram_total - sysload->ram_free) / 1024.0 / 1024,
           sysload->ram_total / 1024.0 / 1024);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(data->ram), info);

  gtk_progress_bar_set_fraction(
      GTK_PROGRESS_BAR(data->swap),
      (double)(sysload->swap_total - sysload->swap_free) /
          ((double)sysload->swap_total + 0.01));
  snprintf(info, sizeof(info), "%.2f GB/%.1f GB",
           (sysload->swap_total - sysload->swap_free) / 1024.0 / 1024,
           sysload->swap_total / 1024.0 / 1024);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(data->swap), info);

  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->net),
                                (sysload->net_rx + sysload->net_tx) /
                                    (1024.0 * 30));
  snprintf(info, sizeof(info), "RX: %.2f MB/s\nTX: %.2f MB/s",
           sysload->net_rx / 1024.0, sysload->net_tx / 1024.0);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(data->net), info);

  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->gpu),
                                sysload->gpu_load / 100.0);

  gtk_progress_bar_set_fraction(
      GTK_PROGRESS_BAR(data->vram),
      (double)(sysload->vram_total - sysload->vram_free) /
          ((double)sysload->vram_total + 0.01));
  snprintf(info, sizeof(info), "%.2f GB/%.1f GB",
           (sysload->vram_total - sysload->vram_free) / 1024.0 / 1024,
           sysload->vram_total / 1024.0 / 1024);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(data->vram), info);

  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->disk),
                                (sysload->disk_read + sysload->disk_write) /
                                    (1024.0 * 500));
  snprintf(info, sizeof(info), "Read: %.2f MB/s\nWrite: %.2f MB/s",
           sysload->disk_read / 1024.0, sysload->disk_write / 1024.0);
  gtk_progress_bar_set_text(GTK_PROGRESS_BAR(data->disk), info);

  gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(data->battery),
                                (double)sysload->battery_level / 100.0);
  return TRUE;
}

static gboolean on_click(GtkWidget* widget, GdkEventButton* event,
                         gpointer data) {
  if (event->button != 1)
    return FALSE;
  g_spawn_async(NULL, (gchar*[]){"resources", NULL}, NULL, G_SPAWN_SEARCH_PATH,
                NULL, NULL, NULL, NULL);
  return TRUE;
}

static gboolean on_enter(GtkWidget* widget, GdkEventCrossing* event,
                         gpointer raw_data) {
  PluginData* data = (PluginData*)raw_data;
  data->info_time = g_get_monotonic_time() + 50000;
  show_info(data, TRUE);
  return TRUE;
}

static gboolean on_leave(GtkWidget* widget, GdkEventCrossing* event,
                         gpointer raw_data) {
  PluginData* data = (PluginData*)raw_data;
  if (g_get_monotonic_time() < data->info_time)
    return TRUE;
  show_info(data, FALSE);
  return TRUE;
}

static gboolean on_size_changed(XfcePanelPlugin* plugin, gint size,
                                gpointer raw_data) {
  PluginData* data = (PluginData*)raw_data;
  GtkRequisition req;
  gtk_widget_get_preferred_size(data->event_box, NULL, &req);
  gtk_widget_set_size_request(GTK_WIDGET(plugin), req.width, req.height);
  return TRUE;
}

static void plugin_construct(XfcePanelPlugin* plugin) {
  PluginData* data = g_new0(PluginData, 1);

  GtkCssProvider* provider = gtk_css_provider_new();
  gtk_css_provider_load_from_data(
      provider,
      "progressbar.cpu progress { background: #1c71d8; border-color: #1c71d8 }"
      "progressbar.ram progress { background: #2ec27e; border-color: #2ec27e }"
      "progressbar.swap progress { background: #f5c211; border-color: #f5c211 }"
      "progressbar.net progress { background: #e66100; border-color: #e66100 }"
      "progressbar.gpu progress { background: #a51d2d; border-color: #a51d2d }"
      "progressbar.vram progress { background: #613583; border-color: #613583 }"
      "progressbar.disk progress { background: #40c8ed; border-color: #40c8ed }"
      "progressbar.battery progress { background: #8888ff; border-color: "
      "#8888ff }",
      -1, NULL);
  gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                            GTK_STYLE_PROVIDER(provider),
                                            GTK_STYLE_PROVIDER_PRIORITY_USER);

  data->plugin = plugin;
  data->event_box = gtk_event_box_new();
  gtk_widget_add_events(data->event_box, GDK_BUTTON_PRESS_MASK |
                                             GDK_ENTER_NOTIFY_MASK |
                                             GDK_LEAVE_NOTIFY_MASK);

  g_signal_connect(data->event_box, "button-press-event", G_CALLBACK(on_click),
                   NULL);
  g_signal_connect(data->event_box, "enter-notify-event", G_CALLBACK(on_enter),
                   data);
  g_signal_connect(data->event_box, "leave-notify-event", G_CALLBACK(on_leave),
                   data);
  GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add(GTK_CONTAINER(data->event_box), box);
  gtk_widget_set_valign(data->event_box, GTK_ALIGN_CENTER);

  data->cpu = gtk_progress_bar_new();
  data->ram = gtk_progress_bar_new();
  data->swap = gtk_progress_bar_new();
  data->net = gtk_progress_bar_new();
  data->gpu = gtk_progress_bar_new();
  data->vram = gtk_progress_bar_new();
  data->disk = gtk_progress_bar_new();
  data->battery = gtk_progress_bar_new();

  gtk_style_context_add_class(gtk_widget_get_style_context(data->cpu), "cpu");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->ram), "ram");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->swap), "swap");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->net), "net");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->gpu), "gpu");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->vram), "vram");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->disk), "disk");
  gtk_style_context_add_class(gtk_widget_get_style_context(data->battery),
                              "battery");

  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("cpu"));
  gtk_container_add(GTK_CONTAINER(box), data->cpu);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("ram"));
  gtk_container_add(GTK_CONTAINER(box), data->ram);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("swap"));
  gtk_container_add(GTK_CONTAINER(box), data->swap);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("net"));
  gtk_container_add(GTK_CONTAINER(box), data->net);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("gpu"));
  gtk_container_add(GTK_CONTAINER(box), data->gpu);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("vram"));
  gtk_container_add(GTK_CONTAINER(box), data->vram);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("disk"));
  gtk_container_add(GTK_CONTAINER(box), data->disk);
  gtk_container_add(GTK_CONTAINER(box), gtk_label_new("bat"));
  gtk_container_add(GTK_CONTAINER(box), data->battery);

  update(data);
  update(data);
  g_timeout_add(300, update, data);
  g_signal_connect(G_OBJECT(plugin), "size-changed",
                   G_CALLBACK(on_size_changed), data);
  gtk_container_add(GTK_CONTAINER(plugin), data->event_box);
  gtk_widget_show_all(GTK_WIDGET(plugin));
}

XFCE_PANEL_PLUGIN_REGISTER(plugin_construct)
