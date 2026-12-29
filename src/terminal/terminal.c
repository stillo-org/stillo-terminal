/* Stillo Terminal: start-up, command line and shared settings. See terminal.h for the structure. */
#include "terminal.h"
#include "../settings/app-preferences.h"
#include <fontconfig/fontconfig.h>
#include <string.h>
#ifdef GDK_WINDOWING_WAYLAND
#include <gdk/gdkwayland.h>
#include <wayland-client-core.h>
#endif

GSettings *term_prefs, *clipboard_prefs, *interface_prefs;
GtkApplication *term_app;
int term_exit_status;
double term_font_scale = 1.0;

static GSettings *optional_settings(const char *id) {
    GSettingsSchemaSource *source = g_settings_schema_source_get_default();
    g_autoptr(GSettingsSchema) schema = source ? g_settings_schema_source_lookup(source, id, TRUE) : NULL;
    return schema ? g_settings_new_full(schema, NULL, NULL) : NULL;
}

static void usage(GApplicationCommandLine *cl) {
    g_application_command_line_printerr(cl,
        "Usage: stillo-terminal [--working-directory DIR] [--layout NAME] [--new-window] [-- COMMAND ARGS...]\n"
        "       stillo-terminal -e COMMAND ARGS...\n");
}

static void present_first(GSimpleAction *a, GVariant *p, gpointer unused) {
    (void)a; (void)p; (void)unused;
    GList *all = win_all();
    if (all) win_present(all->data);
}

static gboolean started;

static int command_line(GApplication *app, GApplicationCommandLine *cl, gpointer data) {
    int argc = 0;
    g_auto(GStrv) argv = g_application_command_line_get_arguments(cl, &argc);
    const char *dir = NULL, *layout = NULL;
    char **command = data;
    gboolean new_window = FALSE;
    for (int i = 1; i < argc; i++) {
        if (g_str_equal(argv[i], "--working-directory") && i + 1 < argc) dir = argv[++i];
        else if (g_str_has_prefix(argv[i], "--working-directory=")) dir = argv[i] + 20;
        else if (g_str_equal(argv[i], "--layout") && i + 1 < argc) layout = argv[++i];
        else if (g_str_equal(argv[i], "--new-window")) new_window = TRUE;
        else if (g_str_equal(argv[i], "--help") || g_str_equal(argv[i], "-h")) {
            usage(cl);
            return 0;
        } else {
            usage(cl);
            return 2;
        }
    }
    g_autofree char *cwd = NULL;
    if (dir) {
        cwd = g_path_is_absolute(dir) ? g_strdup(dir)
                                      : g_build_filename(g_application_command_line_get_cwd(cl), dir, NULL);
    } else if (started || command) {
        /* A launcher started from a terminal opens where it was started. */
        const char *from = g_application_command_line_get_cwd(cl);
        if (from && !g_str_equal(from, "/")) cwd = g_strdup(from);
    }
    gboolean first = !started;
    started = TRUE;
    (void)new_window;
    if (command) {
        Win *w = win_new(FALSE);
        w->command_mode = TRUE;
        win_add_tab(w, cwd, command);
        win_present(w);
        return 0;
    }
    if (first && !dir && !layout && session_restore()) return 0;
    Win *w = win_new(TRUE);
    g_autofree char *preferred = g_settings_get_string(term_prefs, "default-layout");
    const char *use = layout ? layout : (first && !dir && *preferred ? preferred : NULL);
    if (use) {
        win_add_tab(w, cwd, NULL);
        if (!layout_apply(w, use)) g_application_command_line_printerr(cl, "No layout called %s.\n", use);
    } else win_add_tab(w, cwd, NULL);
    win_present(w);
    (void)app;
    return 0;
}

#ifdef GDK_WINDOWING_WAYLAND
/* GDK sends libwayland's messages to debug output, so a protocol error leaves only "Error 71" in the
 * journal. Print them, so the next one says which request the compositor refused. */
static void wayland_log(const char *format, va_list args) {
    fputs("stillo-terminal: wayland: ", stderr);
    vfprintf(stderr, format, args);
}
#endif

static void startup(GApplication *app, gpointer unused) {
    (void)unused;
    g_set_application_name("Terminal");
    gtk_icon_theme_add_resource_path(gtk_icon_theme_get_default(), "/org/stillo/app/icons");
    gtk_window_set_default_icon_name("org.stillo.Terminal");
    style_install();
#ifdef GDK_WINDOWING_WAYLAND
    if (GDK_IS_WAYLAND_DISPLAY(gdk_display_get_default())) wl_log_set_handler_client(wayland_log);
#endif
    GSimpleAction *present = g_simple_action_new("present", NULL);
    g_signal_connect(present, "activate", G_CALLBACK(present_first), NULL);
    g_action_map_add_action(G_ACTION_MAP(app), G_ACTION(present));
    g_object_unref(present);
}

/* stillo-terminal --list actions|themes|layouts: tab-separated lines for Stillo Settings > Terminal, which keeps
 * no copy of these lists. */
static int list(const char *what) {
    if (g_str_equal(what, "actions")) {
        guint n = 0;
        const Action *a = action_list(&n);
        for (guint i = 0; i < n; i++)
            g_print("%s\t%s\t%s\t%s\t%s\n", a[i].id, a[i].label, a[i].group, a[i].accel ? a[i].accel : "",
                    a[i].leader ? a[i].leader : "");
    } else if (g_str_equal(what, "themes")) {
        for (guint i = 0; i < theme_count(); i++) {
            const Theme *th = theme_at(i);
            g_print("%s\t%s\t%s\t%s\t%s\n", th->id, i == 0 ? "Stillo" : th->name, th->bg, th->fg, th->ansi[4]);
        }
    } else if (g_str_equal(what, "layouts")) {
        g_autoptr(GPtrArray) all = layout_list();
        for (guint i = 0; i < all->len; i++) {
            Layout *l = all->pdata[i];
            g_print("%s\t%s\t%s\n", l->id, l->name, l->description ? l->description : "");
        }
    } else return 2;
    return 0;
}

int main(int argc, char **argv) {
    term_prefs = fg_app_settings("org.stillo.terminal");
    if (!term_prefs) {
        g_printerr("stillo-terminal: the settings schema org.stillo.terminal is not installed.\n");
        return 1;
    }
    if (argc == 3 && g_str_equal(argv[1], "--list")) return list(argv[2]);
    clipboard_prefs = fg_stillo_session() ? optional_settings("org.stillo.desktop") : g_object_ref(term_prefs);
    interface_prefs = optional_settings("org.gnome.desktop.interface");
    /* A command runs in its own process, so that its exit status is the terminal's; otherwise one process holds
     * every window, which is what lets the session be saved and restored as a whole. */
    GApplicationFlags flags = G_APPLICATION_HANDLES_COMMAND_LINE;
    char **command = NULL;
    for (int i = 1; i < argc; i++) {
        if (g_str_equal(argv[i], "--") || g_str_equal(argv[i], "-e") || g_str_equal(argv[i], "-x")) {
            /* GApplication can consume the separator and options belonging to the child. */
            if (i + 1 == argc) {
                g_printerr("A command must follow %s.\n", argv[i]);
                return 2;
            }
            command = &argv[i + 1];
            argv[i] = NULL;
            argc = i;
            flags |= G_APPLICATION_NON_UNIQUE;
            break;
        }
        if (g_str_equal(argv[i], "--working-directory") || g_str_equal(argv[i], "--layout")) i++;
    }
    if (g_getenv("STILLO_TERMINAL_NON_UNIQUE")) flags |= G_APPLICATION_NON_UNIQUE;
    /* Initialize fontconfig before VTE queries fonts, including on newer host libraries. */
    FcInit();
    term_app = gtk_application_new("org.stillo.Terminal", flags);
    g_signal_connect(term_app, "startup", G_CALLBACK(startup), NULL);
    g_signal_connect(term_app, "command-line", G_CALLBACK(command_line), command);
    int status = g_application_run(G_APPLICATION(term_app), argc, argv);
    g_object_unref(term_app);
    if (clipboard_prefs) g_object_unref(clipboard_prefs);
    if (interface_prefs) g_object_unref(interface_prefs);
    g_object_unref(term_prefs);
    return status ? status : term_exit_status;
}
