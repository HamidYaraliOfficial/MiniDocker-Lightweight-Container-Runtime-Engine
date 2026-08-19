#define _GNU_SOURCE
#include <gtk/gtk.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>

#include "i18n.h"
#include "theme.h"
#include "../include/common.h"
#include "../include/container.h"
#include "../include/image.h"
#include "../include/monitor.h"
#include "../include/logs.h"

/* ---------------------------------------------------------------------
 * Global application state
 * ------------------------------------------------------------------- */
typedef struct {
    GtkWidget *window;
    GtkWidget *header_bar;
    GtkWidget *notebook;

    /* Containers tab */
    GtkWidget *containers_view;
    GtkListStore *containers_store;
    GtkWidget *btn_new, *btn_start, *btn_stop, *btn_restart;
    GtkWidget *btn_pause, *btn_resume, *btn_remove, *btn_refresh_c;

    /* Images tab */
    GtkWidget *images_view;
    GtkListStore *images_store;
    GtkWidget *btn_build;

    /* Monitor tab */
    GtkWidget *monitor_view;
    GtkListStore *monitor_store;
    guint monitor_timer_id;

    /* Logs tab */
    GtkWidget *logs_combo;
    GtkWidget *logs_textview;
    GtkTextBuffer *logs_buffer;

    /* Settings tab */
    GtkWidget *theme_combo;
    GtkWidget *lang_combo;
    GtkWidget *open_time_entry;
    GtkWidget *close_time_entry;
    GtkWidget *slot_duration_spin;
    GtkWidget *next_slot_label;

    GtkWidget *statusbar;
    guint status_ctx;

    GtkCssProvider *css_provider;
    md_theme_t current_theme;
    md_lang_t current_lang;

    /* Support hours state, entered by the user (defaults are placeholders) */
    int open_hour, open_minute;
    int close_hour, close_minute;
    int slot_minutes;
} md_app_t;

static md_app_t APP;

/* Forward declarations */
static void refresh_containers_view(md_app_t *app);
static void refresh_monitor_view(md_app_t *app);
static void apply_language(md_app_t *app, md_lang_t lang);
static void apply_theme(md_app_t *app, md_theme_t theme);
static void rebuild_ui_labels(md_app_t *app);
static void compute_next_slot(md_app_t *app);

static void set_status(md_app_t *app, const char *msg) {
    gtk_statusbar_pop(GTK_STATUSBAR(app->statusbar), app->status_ctx);
    gtk_statusbar_push(GTK_STATUSBAR(app->statusbar), app->status_ctx, msg);
}

#define TR(id) i18n_get(APP.current_lang, id)

/* ---------------------------------------------------------------------
 * Theme / language application
 * ------------------------------------------------------------------- */
static void apply_theme(md_app_t *app, md_theme_t theme) {
    app->current_theme = theme;
    const char *css = theme_get_css(theme);
    GError *err = NULL;
    gtk_css_provider_load_from_data(app->css_provider, css, -1, &err);
    if (err) {
        g_warning("CSS load error: %s", err->message);
        g_error_free(err);
    }
}

static void apply_language(md_app_t *app, md_lang_t lang) {
    app->current_lang = lang;
    GtkTextDirection dir = i18n_is_rtl(lang) ? GTK_TEXT_DIR_RTL : GTK_TEXT_DIR_LTR;
    gtk_widget_set_default_direction(dir);
    if (app->window) {
        gtk_widget_set_direction(app->window, dir);
        gtk_widget_queue_resize(app->window);
    }
    rebuild_ui_labels(app);
}

/* ---------------------------------------------------------------------
 * Containers tab: list store columns
 * 0=id 1=name 2=image 3=state 4=pid
 * ------------------------------------------------------------------- */
enum { COL_C_ID, COL_C_NAME, COL_C_IMAGE, COL_C_STATE, COL_C_PID, COL_C_N };

static void refresh_containers_view(md_app_t *app) {
    gtk_list_store_clear(app->containers_store);
    md_container_t *list;
    int n = 0;
    container_list(&list, &n);
    for (int i = 0; i < n; i++) {
        GtkTreeIter it;
        gtk_list_store_append(app->containers_store, &it);
        gtk_list_store_set(app->containers_store, &it,
            COL_C_ID, list[i].id,
            COL_C_NAME, list[i].name,
            COL_C_IMAGE, list[i].image,
            COL_C_STATE, md_state_str(list[i].state),
            COL_C_PID, list[i].pid,
            -1);
    }
    free(list);
}

static int get_selected_container(md_app_t *app, md_container_t *out) {
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->containers_view));
    GtkTreeModel *model;
    GtkTreeIter it;
    if (!gtk_tree_selection_get_selected(sel, &model, &it)) return 0;
    gchar *id;
    gtk_tree_model_get(model, &it, COL_C_ID, &id, -1);
    int rc = container_load(id, out) == MD_OK;
    g_free(id);
    return rc;
}

/* ---------------------------------------------------------------------
 * "New Container" dialog
 * ------------------------------------------------------------------- */
static void on_new_container_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    GtkWidget *dlg = gtk_dialog_new_with_buttons(TR(T_BTN_NEW),
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
        TR(T_BTN_CANCEL), GTK_RESPONSE_CANCEL,
        TR(T_BTN_APPLY), GTK_RESPONSE_APPLY, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, 420);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 14);
    gtk_container_add(GTK_CONTAINER(content), grid);

    int row = 0;
    GtkWidget *l_name = gtk_label_new(TR(T_LBL_NAME));
    GtkWidget *e_name = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(grid), l_name, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_name, 1, row, 2, 1);
    row++;

    GtkWidget *l_image = gtk_label_new(TR(T_LBL_IMAGE));
    GtkWidget *e_image = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_image), "alpine");
    gtk_grid_attach(GTK_GRID(grid), l_image, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_image, 1, row, 2, 1);
    row++;

    GtkWidget *l_cmd = gtk_label_new(TR(T_LBL_COMMAND));
    GtkWidget *e_cmd = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_cmd), "/bin/sh");
    gtk_grid_attach(GTK_GRID(grid), l_cmd, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_cmd, 1, row, 2, 1);
    row++;

    GtkWidget *l_mem = gtk_label_new(TR(T_LBL_MEM_LIMIT));
    GtkAdjustment *adj_mem = gtk_adjustment_new(256, 0, 65536, 32, 128, 0);
    GtkWidget *s_mem = gtk_spin_button_new(adj_mem, 1, 0);
    gtk_grid_attach(GTK_GRID(grid), l_mem, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), s_mem, 1, row, 2, 1);
    row++;

    GtkWidget *l_cpu = gtk_label_new(TR(T_LBL_CPU_LIMIT));
    GtkAdjustment *adj_cpu = gtk_adjustment_new(1.0, 0.1, 64.0, 0.1, 1.0, 0);
    GtkWidget *s_cpu = gtk_spin_button_new(adj_cpu, 0.1, 2);
    gtk_grid_attach(GTK_GRID(grid), l_cpu, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), s_cpu, 1, row, 2, 1);
    row++;

    GtkWidget *l_disk = gtk_label_new(TR(T_LBL_DISK_LIMIT));
    GtkAdjustment *adj_disk = gtk_adjustment_new(1024, 0, 1048576, 128, 1024, 0);
    GtkWidget *s_disk = gtk_spin_button_new(adj_disk, 1, 0);
    gtk_grid_attach(GTK_GRID(grid), l_disk, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), s_disk, 1, row, 2, 1);
    row++;

    GtkWidget *c_net = gtk_check_button_new_with_label(TR(T_LBL_NETWORK));
    gtk_grid_attach(GTK_GRID(grid), c_net, 0, row, 3, 1);
    row++;

    GtkWidget *l_mounts = gtk_label_new(TR(T_LBL_MOUNTS));
    GtkWidget *e_mounts = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(grid), l_mounts, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_mounts, 1, row, 2, 1);
    row++;

    GtkWidget *l_restart = gtk_label_new(TR(T_LBL_RESTART_POLICY));
    GtkWidget *combo_restart = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_restart), "no");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_restart), "on-failure");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo_restart), "always");
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo_restart), 0);
    gtk_grid_attach(GTK_GRID(grid), l_restart, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), combo_restart, 1, row, 2, 1);
    row++;

    gtk_widget_show_all(dlg);
    int response = gtk_dialog_run(GTK_DIALOG(dlg));
    if (response == GTK_RESPONSE_APPLY) {
        md_container_t c;
        memset(&c, 0, sizeof(c));
        snprintf(c.name, sizeof(c.name), "%s", gtk_entry_get_text(GTK_ENTRY(e_name)));
        snprintf(c.image, sizeof(c.image), "%s", gtk_entry_get_text(GTK_ENTRY(e_image)));
        snprintf(c.command, sizeof(c.command), "%s", gtk_entry_get_text(GTK_ENTRY(e_cmd)));
        c.mem_limit_mb = (long)gtk_spin_button_get_value(GTK_SPIN_BUTTON(s_mem));
        c.cpu_limit_cores = gtk_spin_button_get_value(GTK_SPIN_BUTTON(s_cpu));
        c.disk_limit_mb = (long)gtk_spin_button_get_value(GTK_SPIN_BUTTON(s_disk));
        c.net_enabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(c_net)) ? 1 : 0;
        snprintf(c.mounts, sizeof(c.mounts), "%s", gtk_entry_get_text(GTK_ENTRY(e_mounts)));
        c.restart_policy = gtk_combo_box_get_active(GTK_COMBO_BOX(combo_restart));

        if (strlen(c.name) > 0 && strlen(c.image) > 0) {
            if (container_create(&c) == MD_OK) {
                set_status(app, TR(T_MSG_CREATED));
                refresh_containers_view(app);
            }
        }
    }
    gtk_widget_destroy(dlg);
}

static void on_start_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    md_container_t c;
    if (get_selected_container(app, &c)) {
        container_start(&c);
        refresh_containers_view(app);
        set_status(app, c.name);
    }
}

static void on_stop_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    md_container_t c;
    if (get_selected_container(app, &c)) {
        container_stop(&c, 10);
        refresh_containers_view(app);
    }
}

static void on_restart_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    md_container_t c;
    if (get_selected_container(app, &c)) {
        container_restart(&c);
        refresh_containers_view(app);
    }
}

static void on_pause_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    md_container_t c;
    if (get_selected_container(app, &c)) {
        container_pause(&c);
        refresh_containers_view(app);
    }
}

static void on_resume_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    md_container_t c;
    if (get_selected_container(app, &c)) {
        container_resume(&c);
        refresh_containers_view(app);
    }
}

static void on_remove_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    md_container_t c;
    if (!get_selected_container(app, &c)) return;

    GtkWidget *confirm = gtk_message_dialog_new(GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
        "%s", TR(T_MSG_CONFIRM_REMOVE));
    int resp = gtk_dialog_run(GTK_DIALOG(confirm));
    gtk_widget_destroy(confirm);
    if (resp == GTK_RESPONSE_YES) {
        container_remove(&c);
        refresh_containers_view(app);
    }
}

static void on_refresh_containers_clicked(GtkButton *btn, gpointer user_data) {
    refresh_containers_view((md_app_t *)user_data);
}

/* ---------------------------------------------------------------------
 * Images tab
 * ------------------------------------------------------------------- */
enum { COL_I_NAME, COL_I_TAG, COL_I_SIZE, COL_I_N };

static void on_build_image_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    GtkWidget *dlg = gtk_dialog_new_with_buttons(TR(T_BTN_BUILD),
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
        TR(T_BTN_CANCEL), GTK_RESPONSE_CANCEL,
        TR(T_BTN_APPLY), GTK_RESPONSE_APPLY, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 420, 220);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 14);
    gtk_container_add(GTK_CONTAINER(content), grid);

    GtkWidget *l_file = gtk_label_new("Dockerfile:");
    GtkWidget *e_file = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_file), "Dockerfile");
    gtk_grid_attach(GTK_GRID(grid), l_file, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_file, 1, 0, 2, 1);

    GtkWidget *l_name = gtk_label_new(TR(T_LBL_NAME));
    GtkWidget *e_name = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(grid), l_name, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_name, 1, 1, 2, 1);

    GtkWidget *l_tag = gtk_label_new("Tag:");
    GtkWidget *e_tag = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_tag), "latest");
    gtk_grid_attach(GTK_GRID(grid), l_tag, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_tag, 1, 2, 2, 1);

    gtk_widget_show_all(dlg);
    int response = gtk_dialog_run(GTK_DIALOG(dlg));
    if (response == GTK_RESPONSE_APPLY) {
        const char *file = gtk_entry_get_text(GTK_ENTRY(e_file));
        const char *name = gtk_entry_get_text(GTK_ENTRY(e_name));
        const char *tag = gtk_entry_get_text(GTK_ENTRY(e_tag));
        if (strlen(name) > 0) {
            image_build_from_dockerfile(file, name, tag);
            GtkTreeIter it;
            gtk_list_store_append(app->images_store, &it);
            gtk_list_store_set(app->images_store, &it,
                COL_I_NAME, name, COL_I_TAG, tag, COL_I_SIZE, "-", -1);
        }
    }
    gtk_widget_destroy(dlg);
}

/* ---------------------------------------------------------------------
 * Monitor tab
 * ------------------------------------------------------------------- */
enum { COL_M_NAME, COL_M_STATE, COL_M_CPU, COL_M_MEM, COL_M_UPTIME, COL_M_N };

static void refresh_monitor_view(md_app_t *app) {
    gtk_list_store_clear(app->monitor_store);
    md_stat_row_t *rows;
    int n;
    monitor_snapshot(&rows, &n);
    for (int i = 0; i < n; i++) {
        char cpu_buf[32], mem_buf[32], up_buf[32];
        snprintf(cpu_buf, sizeof(cpu_buf), "%.1f%%", rows[i].cpu_pct);
        snprintf(mem_buf, sizeof(mem_buf), "%.1f", rows[i].mem_used_kb / 1024.0);
        snprintf(up_buf, sizeof(up_buf), "%lds", rows[i].uptime_sec);
        GtkTreeIter it;
        gtk_list_store_append(app->monitor_store, &it);
        gtk_list_store_set(app->monitor_store, &it,
            COL_M_NAME, rows[i].name,
            COL_M_STATE, md_state_str(rows[i].state),
            COL_M_CPU, cpu_buf,
            COL_M_MEM, mem_buf,
            COL_M_UPTIME, up_buf, -1);
    }
    monitor_free_rows(rows);
}

static gboolean monitor_timer_cb(gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    refresh_monitor_view(app);
    return G_SOURCE_CONTINUE;
}

/* ---------------------------------------------------------------------
 * Logs tab
 * ------------------------------------------------------------------- */
static void on_logs_refresh_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    const char *id = gtk_entry_get_text(GTK_ENTRY(app->logs_combo));
    if (strlen(id) == 0) return;
    char path[MD_MAX_PATH];
    logs_get_path(id, path, sizeof(path));
    FILE *f = fopen(path, "r");
    gtk_text_buffer_set_text(app->logs_buffer, "", -1);
    if (!f) return;
    char line[1024];
    GtkTextIter end;
    while (fgets(line, sizeof(line), f)) {
        gtk_text_buffer_get_end_iter(app->logs_buffer, &end);
        gtk_text_buffer_insert(app->logs_buffer, &end, line, -1);
    }
    fclose(f);
}

/* ---------------------------------------------------------------------
 * Settings tab: theme, language, and configurable support hours
 * ------------------------------------------------------------------- */
static void compute_next_slot(md_app_t *app) {
    time_t now = time(NULL);
    struct tm tmv;
    localtime_r(&now, &tmv);

    int cur_minutes = tmv.tm_hour * 60 + tmv.tm_min;
    int open_minutes = app->open_hour * 60 + app->open_minute;
    int close_minutes = app->close_hour * 60 + app->close_minute;
    int slot = app->slot_minutes > 0 ? app->slot_minutes : 30;

    char buf[128];
    if (close_minutes <= open_minutes || slot <= 0) {
        snprintf(buf, sizeof(buf), "--:--");
    } else if (cur_minutes < open_minutes) {
        snprintf(buf, sizeof(buf), "%02d:%02d", app->open_hour, app->open_minute);
    } else if (cur_minutes >= close_minutes) {
        snprintf(buf, sizeof(buf), "%02d:%02d (%s)", app->open_hour, app->open_minute,
                 app->current_lang == LANG_FA ? "فردا" :
                 app->current_lang == LANG_ZH ? "明天" : "tomorrow");
    } else {
        int elapsed = cur_minutes - open_minutes;
        int slots_passed = elapsed / slot;
        int next_minutes = open_minutes + (slots_passed + 1) * slot;
        if (next_minutes >= close_minutes) {
            snprintf(buf, sizeof(buf), "%02d:%02d (%s)", app->open_hour, app->open_minute,
                     app->current_lang == LANG_FA ? "فردا" :
                     app->current_lang == LANG_ZH ? "明天" : "tomorrow");
        } else {
            snprintf(buf, sizeof(buf), "%02d:%02d", next_minutes / 60, next_minutes % 60);
        }
    }
    char full[192];
    snprintf(full, sizeof(full), "%s %s", TR(T_LBL_NEXT_SLOT), buf);
    gtk_label_set_text(GTK_LABEL(app->next_slot_label), full);
}

static void parse_hhmm(const char *text, int *h, int *m) {
    int hh = 0, mm = 0;
    if (sscanf(text, "%d:%d", &hh, &mm) == 2) {
        if (hh >= 0 && hh < 24) *h = hh;
        if (mm >= 0 && mm < 60) *m = mm;
    }
}

static void on_hours_apply_clicked(GtkButton *btn, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    parse_hhmm(gtk_entry_get_text(GTK_ENTRY(app->open_time_entry)),
               &app->open_hour, &app->open_minute);
    parse_hhmm(gtk_entry_get_text(GTK_ENTRY(app->close_time_entry)),
               &app->close_hour, &app->close_minute);
    app->slot_minutes = (int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(app->slot_duration_spin));
    compute_next_slot(app);
    set_status(app, TR(T_STATUS_READY));
}

static void on_theme_changed(GtkComboBox *combo, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    gint idx = gtk_combo_box_get_active(combo);
    if (idx >= 0 && idx < THEME_COUNT) apply_theme(app, (md_theme_t)idx);
}

static void on_lang_changed(GtkComboBox *combo, gpointer user_data) {
    md_app_t *app = (md_app_t *)user_data;
    gint idx = gtk_combo_box_get_active(combo);
    if (idx >= 0 && idx < LANG_COUNT) apply_language(app, (md_lang_t)idx);
}

/* ---------------------------------------------------------------------
 * UI construction
 * ------------------------------------------------------------------- */
static GtkWidget *g_lbl_containers_tab, *g_lbl_images_tab, *g_lbl_monitor_tab,
                  *g_lbl_logs_tab, *g_lbl_settings_tab;
static GtkWidget *g_col_c_id, *g_col_c_name, *g_col_c_image, *g_col_c_state, *g_col_c_pid;
static GtkWidget *g_col_m_name, *g_col_m_state, *g_col_m_cpu, *g_col_m_mem, *g_col_m_uptime;
static GtkWidget *g_lbl_theme, *g_lbl_lang, *g_lbl_hours, *g_lbl_open, *g_lbl_close, *g_lbl_slot;
static GtkWidget *g_no_containers_lbl;

static GtkWidget *make_containers_tab(md_app_t *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);

    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app->btn_new = gtk_button_new_with_label(TR(T_BTN_NEW));
    gtk_style_context_add_class(gtk_widget_get_style_context(app->btn_new), "suggested-action");
    app->btn_start = gtk_button_new_with_label(TR(T_BTN_START));
    app->btn_stop = gtk_button_new_with_label(TR(T_BTN_STOP));
    app->btn_restart = gtk_button_new_with_label(TR(T_BTN_RESTART));
    app->btn_pause = gtk_button_new_with_label(TR(T_BTN_PAUSE));
    app->btn_resume = gtk_button_new_with_label(TR(T_BTN_RESUME));
    app->btn_remove = gtk_button_new_with_label(TR(T_BTN_REMOVE));
    gtk_style_context_add_class(gtk_widget_get_style_context(app->btn_remove), "destructive-action");
    app->btn_refresh_c = gtk_button_new_with_label(TR(T_BTN_REFRESH));

    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_new, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_start, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_stop, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_restart, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_pause, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_resume, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_remove, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(toolbar), app->btn_refresh_c, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), toolbar, FALSE, FALSE, 0);

    app->containers_store = gtk_list_store_new(COL_C_N,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    app->containers_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->containers_store));

    g_col_c_id = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_ID), gtk_cell_renderer_text_new(), "text", COL_C_ID, NULL);
    g_col_c_name = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_NAME), gtk_cell_renderer_text_new(), "text", COL_C_NAME, NULL);
    g_col_c_image = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_IMAGE), gtk_cell_renderer_text_new(), "text", COL_C_IMAGE, NULL);
    g_col_c_state = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_STATE), gtk_cell_renderer_text_new(), "text", COL_C_STATE, NULL);
    g_col_c_pid = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_PID), gtk_cell_renderer_text_new(), "text", COL_C_PID, NULL);

    gtk_tree_view_append_column(GTK_TREE_VIEW(app->containers_view), GTK_TREE_VIEW_COLUMN(g_col_c_id));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->containers_view), GTK_TREE_VIEW_COLUMN(g_col_c_name));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->containers_view), GTK_TREE_VIEW_COLUMN(g_col_c_image));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->containers_view), GTK_TREE_VIEW_COLUMN(g_col_c_state));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->containers_view), GTK_TREE_VIEW_COLUMN(g_col_c_pid));

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), app->containers_view);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);

    g_no_containers_lbl = gtk_label_new(TR(T_MSG_NO_CONTAINERS));
    gtk_box_pack_start(GTK_BOX(box), g_no_containers_lbl, FALSE, FALSE, 4);

    g_signal_connect(app->btn_new, "clicked", G_CALLBACK(on_new_container_clicked), app);
    g_signal_connect(app->btn_start, "clicked", G_CALLBACK(on_start_clicked), app);
    g_signal_connect(app->btn_stop, "clicked", G_CALLBACK(on_stop_clicked), app);
    g_signal_connect(app->btn_restart, "clicked", G_CALLBACK(on_restart_clicked), app);
    g_signal_connect(app->btn_pause, "clicked", G_CALLBACK(on_pause_clicked), app);
    g_signal_connect(app->btn_resume, "clicked", G_CALLBACK(on_resume_clicked), app);
    g_signal_connect(app->btn_remove, "clicked", G_CALLBACK(on_remove_clicked), app);
    g_signal_connect(app->btn_refresh_c, "clicked", G_CALLBACK(on_refresh_containers_clicked), app);

    return box;
}

static GtkWidget *make_images_tab(md_app_t *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);

    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app->btn_build = gtk_button_new_with_label(TR(T_BTN_BUILD));
    gtk_style_context_add_class(gtk_widget_get_style_context(app->btn_build), "suggested-action");
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_build, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), toolbar, FALSE, FALSE, 0);

    app->images_store = gtk_list_store_new(COL_I_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    app->images_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->images_store));
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(app->images_view), -1,
        TR(T_COL_NAME), gtk_cell_renderer_text_new(), "text", COL_I_NAME, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(app->images_view), -1,
        "Tag", gtk_cell_renderer_text_new(), "text", COL_I_TAG, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(app->images_view), -1,
        "Size", gtk_cell_renderer_text_new(), "text", COL_I_SIZE, NULL);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), app->images_view);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);

    g_signal_connect(app->btn_build, "clicked", G_CALLBACK(on_build_image_clicked), app);
    return box;
}

static GtkWidget *make_monitor_tab(md_app_t *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);

    app->monitor_store = gtk_list_store_new(COL_M_N,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    app->monitor_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->monitor_store));

    g_col_m_name = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_NAME), gtk_cell_renderer_text_new(), "text", COL_M_NAME, NULL);
    g_col_m_state = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_STATE), gtk_cell_renderer_text_new(), "text", COL_M_STATE, NULL);
    g_col_m_cpu = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_CPU), gtk_cell_renderer_text_new(), "text", COL_M_CPU, NULL);
    g_col_m_mem = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_MEM), gtk_cell_renderer_text_new(), "text", COL_M_MEM, NULL);
    g_col_m_uptime = (GtkWidget *)gtk_tree_view_column_new_with_attributes(
        TR(T_COL_UPTIME), gtk_cell_renderer_text_new(), "text", COL_M_UPTIME, NULL);

    gtk_tree_view_append_column(GTK_TREE_VIEW(app->monitor_view), GTK_TREE_VIEW_COLUMN(g_col_m_name));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->monitor_view), GTK_TREE_VIEW_COLUMN(g_col_m_state));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->monitor_view), GTK_TREE_VIEW_COLUMN(g_col_m_cpu));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->monitor_view), GTK_TREE_VIEW_COLUMN(g_col_m_mem));
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->monitor_view), GTK_TREE_VIEW_COLUMN(g_col_m_uptime));

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), app->monitor_view);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);

    app->monitor_timer_id = g_timeout_add_seconds(2, monitor_timer_cb, app);
    return box;
}

static GtkWidget *make_logs_tab(md_app_t *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);

    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app->logs_combo = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->logs_combo), "container id / name");
    GtkWidget *btn_refresh = gtk_button_new_with_label(TR(T_BTN_REFRESH));
    gtk_box_pack_start(GTK_BOX(toolbar), app->logs_combo, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), btn_refresh, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), toolbar, FALSE, FALSE, 0);

    app->logs_textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app->logs_textview), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(app->logs_textview), TRUE);
    app->logs_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->logs_textview));

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), app->logs_textview);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);

    g_signal_connect(btn_refresh, "clicked", G_CALLBACK(on_logs_refresh_clicked), app);
    return box;
}

static GtkWidget *make_settings_tab(md_app_t *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);

    /* Appearance card */
    GtkWidget *card1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(card1), "card");
    GtkWidget *grid1 = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid1), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid1), 10);

    g_lbl_theme = gtk_label_new(TR(T_LBL_THEME));
    app->theme_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->theme_combo), TR(T_THEME_LIGHT));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->theme_combo), TR(T_THEME_DARK));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->theme_combo), TR(T_THEME_WINDOWS));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->theme_combo), TR(T_THEME_RED));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->theme_combo), TR(T_THEME_BLUE));
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->theme_combo), THEME_WINDOWS);
    gtk_grid_attach(GTK_GRID(grid1), g_lbl_theme, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid1), app->theme_combo, 1, 0, 1, 1);

    g_lbl_lang = gtk_label_new(TR(T_LBL_LANGUAGE));
    app->lang_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->lang_combo), i18n_lang_name(LANG_EN));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->lang_combo), i18n_lang_name(LANG_FA));
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->lang_combo), i18n_lang_name(LANG_ZH));
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->lang_combo), LANG_EN);
    gtk_grid_attach(GTK_GRID(grid1), g_lbl_lang, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid1), app->lang_combo, 1, 1, 1, 1);

    gtk_box_pack_start(GTK_BOX(card1), grid1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), card1, FALSE, FALSE, 0);

    /* Support hours card - fully user-configurable open/close/slot duration */
    GtkWidget *card2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(card2), "card");

    g_lbl_hours = gtk_label_new(TR(T_LBL_OPEN_HOURS));
    gtk_widget_set_halign(g_lbl_hours, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(card2), g_lbl_hours, FALSE, FALSE, 0);

    GtkWidget *grid2 = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid2), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid2), 10);

    g_lbl_open = gtk_label_new(TR(T_LBL_OPEN_TIME));
    app->open_time_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->open_time_entry), "09:00");
    gtk_entry_set_text(GTK_ENTRY(app->open_time_entry), "09:00");
    gtk_grid_attach(GTK_GRID(grid2), g_lbl_open, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid2), app->open_time_entry, 1, 0, 1, 1);

    g_lbl_close = gtk_label_new(TR(T_LBL_CLOSE_TIME));
    app->close_time_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->close_time_entry), "18:00");
    gtk_entry_set_text(GTK_ENTRY(app->close_time_entry), "18:00");
    gtk_grid_attach(GTK_GRID(grid2), g_lbl_close, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid2), app->close_time_entry, 1, 1, 1, 1);

    g_lbl_slot = gtk_label_new(TR(T_LBL_SLOT_DURATION));
    GtkAdjustment *adj_slot = gtk_adjustment_new(30, 5, 480, 5, 15, 0);
    app->slot_duration_spin = gtk_spin_button_new(adj_slot, 1, 0);
    gtk_grid_attach(GTK_GRID(grid2), g_lbl_slot, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid2), app->slot_duration_spin, 1, 2, 1, 1);

    GtkWidget *btn_apply_hours = gtk_button_new_with_label(TR(T_BTN_APPLY));
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_apply_hours), "suggested-action");
    gtk_grid_attach(GTK_GRID(grid2), btn_apply_hours, 2, 2, 1, 1);

    gtk_box_pack_start(GTK_BOX(card2), grid2, FALSE, FALSE, 0);

    app->next_slot_label = gtk_label_new(TR(T_LBL_NEXT_SLOT));
    gtk_widget_set_halign(app->next_slot_label, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->next_slot_label), "status-ok");
    gtk_box_pack_start(GTK_BOX(card2), app->next_slot_label, FALSE, FALSE, 4);

    gtk_box_pack_start(GTK_BOX(box), card2, FALSE, FALSE, 0);

    app->open_hour = 9; app->open_minute = 0;
    app->close_hour = 18; app->close_minute = 0;
    app->slot_minutes = 30;

    g_signal_connect(app->theme_combo, "changed", G_CALLBACK(on_theme_changed), app);
    g_signal_connect(app->lang_combo, "changed", G_CALLBACK(on_lang_changed), app);
    g_signal_connect(btn_apply_hours, "clicked", G_CALLBACK(on_hours_apply_clicked), app);

    return box;
}

/* Re-apply all visible strings after a language switch. */
static void rebuild_ui_labels(md_app_t *app) {
    gtk_header_bar_set_title(GTK_HEADER_BAR(app->header_bar), TR(T_APP_TITLE));

    gtk_notebook_set_tab_label_text(GTK_NOTEBOOK(app->notebook),
        gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), 0), TR(T_TAB_CONTAINERS));
    gtk_notebook_set_tab_label_text(GTK_NOTEBOOK(app->notebook),
        gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), 1), TR(T_TAB_IMAGES));
    gtk_notebook_set_tab_label_text(GTK_NOTEBOOK(app->notebook),
        gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), 2), TR(T_TAB_MONITOR));
    gtk_notebook_set_tab_label_text(GTK_NOTEBOOK(app->notebook),
        gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), 3), TR(T_TAB_LOGS));
    gtk_notebook_set_tab_label_text(GTK_NOTEBOOK(app->notebook),
        gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), 4), TR(T_TAB_SETTINGS));

    gtk_button_set_label(GTK_BUTTON(app->btn_new), TR(T_BTN_NEW));
    gtk_button_set_label(GTK_BUTTON(app->btn_start), TR(T_BTN_START));
    gtk_button_set_label(GTK_BUTTON(app->btn_stop), TR(T_BTN_STOP));
    gtk_button_set_label(GTK_BUTTON(app->btn_restart), TR(T_BTN_RESTART));
    gtk_button_set_label(GTK_BUTTON(app->btn_pause), TR(T_BTN_PAUSE));
    gtk_button_set_label(GTK_BUTTON(app->btn_resume), TR(T_BTN_RESUME));
    gtk_button_set_label(GTK_BUTTON(app->btn_remove), TR(T_BTN_REMOVE));
    gtk_button_set_label(GTK_BUTTON(app->btn_refresh_c), TR(T_BTN_REFRESH));
    gtk_button_set_label(GTK_BUTTON(app->btn_build), TR(T_BTN_BUILD));
    gtk_label_set_text(GTK_LABEL(g_no_containers_lbl), TR(T_MSG_NO_CONTAINERS));

    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_c_id), TR(T_COL_ID));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_c_name), TR(T_COL_NAME));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_c_image), TR(T_COL_IMAGE));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_c_state), TR(T_COL_STATE));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_c_pid), TR(T_COL_PID));

    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_m_name), TR(T_COL_NAME));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_m_state), TR(T_COL_STATE));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_m_cpu), TR(T_COL_CPU));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_m_mem), TR(T_COL_MEM));
    gtk_tree_view_column_set_title(GTK_TREE_VIEW_COLUMN(g_col_m_uptime), TR(T_COL_UPTIME));

    gtk_label_set_text(GTK_LABEL(g_lbl_theme), TR(T_LBL_THEME));
    gtk_label_set_text(GTK_LABEL(g_lbl_lang), TR(T_LBL_LANGUAGE));
    gtk_label_set_text(GTK_LABEL(g_lbl_hours), TR(T_LBL_OPEN_HOURS));
    gtk_label_set_text(GTK_LABEL(g_lbl_open), TR(T_LBL_OPEN_TIME));
    gtk_label_set_text(GTK_LABEL(g_lbl_close), TR(T_LBL_CLOSE_TIME));
    gtk_label_set_text(GTK_LABEL(g_lbl_slot), TR(T_LBL_SLOT_DURATION));

    compute_next_slot(app);
    set_status(app, TR(T_STATUS_READY));
}

/* ---------------------------------------------------------------------
 * main()
 * ------------------------------------------------------------------- */
int main(int argc, char **argv) {
    gtk_init(&argc, &argv);

    md_mkdir_p(MD_ROOT, 0755);
    md_mkdir_p(MD_CONTAINERS_DIR, 0755);
    md_mkdir_p(MD_IMAGES_DIR, 0755);
    md_mkdir_p(MD_LOGS_DIR, 0755);

    memset(&APP, 0, sizeof(APP));
    APP.current_theme = THEME_WINDOWS;
    APP.current_lang = LANG_EN;

    APP.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(APP.window), 980, 640);
    g_signal_connect(APP.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    APP.header_bar = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(APP.header_bar), TRUE);
    gtk_header_bar_set_title(GTK_HEADER_BAR(APP.header_bar), TR(T_APP_TITLE));
    gtk_window_set_titlebar(GTK_WINDOW(APP.window), APP.header_bar);

    GtkWidget *root_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(APP.window), root_box);

    APP.notebook = gtk_notebook_new();
    gtk_box_pack_start(GTK_BOX(root_box), APP.notebook, TRUE, TRUE, 0);

    gtk_notebook_append_page(GTK_NOTEBOOK(APP.notebook), make_containers_tab(&APP),
        gtk_label_new(TR(T_TAB_CONTAINERS)));
    gtk_notebook_append_page(GTK_NOTEBOOK(APP.notebook), make_images_tab(&APP),
        gtk_label_new(TR(T_TAB_IMAGES)));
    gtk_notebook_append_page(GTK_NOTEBOOK(APP.notebook), make_monitor_tab(&APP),
        gtk_label_new(TR(T_TAB_MONITOR)));
    gtk_notebook_append_page(GTK_NOTEBOOK(APP.notebook), make_logs_tab(&APP),
        gtk_label_new(TR(T_TAB_LOGS)));
    gtk_notebook_append_page(GTK_NOTEBOOK(APP.notebook), make_settings_tab(&APP),
        gtk_label_new(TR(T_TAB_SETTINGS)));

    APP.statusbar = gtk_statusbar_new();
    APP.status_ctx = gtk_statusbar_get_context_id(GTK_STATUSBAR(APP.statusbar), "main");
    gtk_box_pack_end(GTK_BOX(root_box), APP.statusbar, FALSE, FALSE, 0);

    APP.css_provider = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(APP.css_provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    apply_theme(&APP, THEME_WINDOWS);

    refresh_containers_view(&APP);
    refresh_monitor_view(&APP);
    compute_next_slot(&APP);
    set_status(&APP, TR(T_STATUS_READY));

    gtk_widget_show_all(APP.window);
    gtk_main();
    return 0;
}
