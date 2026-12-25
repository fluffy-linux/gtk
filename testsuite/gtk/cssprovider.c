#include <gtk/gtk.h>

static void
assert_section_is_not_null (GtkCssProvider *provider,
                            GtkCssSection  *section,
                            const GError   *error,
                            gpointer        unused)
{
  g_assert (section != NULL);
}

static void
test_section_in_load_from_data (void)
{
  GtkCssProvider *provider;

  provider = gtk_css_provider_new ();
  g_signal_connect (provider, "parsing-error",
                    G_CALLBACK (assert_section_is_not_null), NULL);
  gtk_css_provider_load_from_data (provider, "random garbage goes here", -1, NULL);
  g_object_unref (provider);
}

static void
test_section_in_style_property (void)
{
  GtkCssProvider *provider;
  GtkWidgetClass *widget_class;
  GtkWidgetPath *path;
  GParamSpec *pspec;
  GValue value = G_VALUE_INIT;

  provider = gtk_css_provider_new ();
  g_signal_connect (provider, "parsing-error",
                    G_CALLBACK (assert_section_is_not_null), NULL);
  gtk_css_provider_load_from_data (provider, "* { -GtkWidget-interior-focus: random garbage goes here; }", -1, NULL);

  widget_class = g_type_class_ref (GTK_TYPE_WIDGET);
  pspec = gtk_widget_class_find_style_property (widget_class, "interior-focus");
  g_assert (pspec);
  path = gtk_widget_path_new ();
  gtk_widget_path_append_type (path, GTK_TYPE_WIDGET);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS;
  gtk_style_provider_get_style_property (GTK_STYLE_PROVIDER (provider), path, 0, pspec, &value);
G_GNUC_END_IGNORE_DEPRECATIONS;

  gtk_widget_path_unref (path);
  g_type_class_unref (widget_class);
  g_object_unref (provider);
}

static void
test_section_load_nonexisting_file (void)
{
  GtkCssProvider *provider;

  provider = gtk_css_provider_new ();
  g_signal_connect (provider, "parsing-error",
                    G_CALLBACK (assert_section_is_not_null), NULL);
  gtk_css_provider_load_from_path (provider, "this/path/does/absolutely/not/exist.css", NULL);
  g_object_unref (provider);
}

/* A window's style, by a context of its own: "changed" comes once for each
 * load of the theme.
 */
static GtkStyleContext *
get_window_context (void)
{
  GtkStyleContext *context;
  GtkWidgetPath *path;

  path = gtk_widget_path_new ();
  gtk_widget_path_append_type (path, GTK_TYPE_WINDOW);
  gtk_widget_path_iter_set_object_name (path, -1, "window");
  gtk_widget_path_iter_add_class (path, -1, GTK_STYLE_CLASS_BACKGROUND);

  context = gtk_style_context_new ();
  gtk_style_context_set_path (context, path);
  gtk_widget_path_unref (path);

  return context;
}

static gboolean
is_dark (GtkStyleContext *context)
{
  GdkRGBA color;

  g_assert_true (gtk_style_context_lookup_color (context, "theme_bg_color", &color));

  return color.red < 0.5;
}

static void
count_load (GtkStyleContext *context,
            guint           *loads)
{
  (*loads)++;
}

static void
test_builtin_theme_loaded_once (void)
{
  GtkSettings *settings = gtk_settings_get_default ();
  GtkStyleContext *context;
  guint loads = 0;

  g_object_set (settings,
                "gtk-theme-name", "Adwaita",
                "gtk-application-prefer-dark-theme", FALSE,
                NULL);
  context = get_window_context ();
  g_signal_connect (context, "changed", G_CALLBACK (count_load), &loads);
  g_assert_false (is_dark (context));

  /* the same values once more: the theme stays */
  g_object_set (settings,
                "gtk-theme-name", "Adwaita",
                "gtk-application-prefer-dark-theme", FALSE,
                NULL);
  g_assert_cmpuint (loads, ==, 0);
  g_assert_false (is_dark (context));

  /* the other variant, and back */
  g_object_set (settings, "gtk-application-prefer-dark-theme", TRUE, NULL);
  g_assert_cmpuint (loads, ==, 1);
  g_assert_true (is_dark (context));

  g_object_set (settings, "gtk-application-prefer-dark-theme", FALSE, NULL);
  g_assert_cmpuint (loads, ==, 2);
  g_assert_false (is_dark (context));

  g_object_unref (context);
}

static void
prefer_dark (GtkStyleContext *context,
             gpointer         data)
{
  g_signal_handlers_disconnect_by_func (context, prefer_dark, data);
  g_object_set (gtk_settings_get_default (), "gtk-application-prefer-dark-theme", TRUE, NULL);
}

static void
test_builtin_theme_changed_in_load (void)
{
  GtkSettings *settings = gtk_settings_get_default ();
  GtkStyleContext *context;

  g_object_set (settings,
                "gtk-theme-name", "HighContrast",
                "gtk-application-prefer-dark-theme", FALSE,
                NULL);
  context = get_window_context ();

  /* the light variant is loaded, and within that the dark one */
  g_signal_connect (context, "changed", G_CALLBACK (prefer_dark), NULL);
  g_object_set (settings, "gtk-theme-name", "Adwaita", NULL);
  g_assert_true (is_dark (context));

  g_object_set (settings, "gtk-application-prefer-dark-theme", FALSE, NULL);
  g_assert_false (is_dark (context));

  g_object_unref (context);
}

/* The inspector shows where the theme sets a value.  It has GTK keep that,
 * for good: the last test.
 */
static void
test_builtin_theme_inspected (void)
{
  GtkStyleContext *context;

  context = get_window_context ();
  g_assert_null (gtk_style_context_get_section (context, "color"));
  g_object_unref (context);

  gtk_window_set_interactive_debugging (TRUE);

  /* (another context: one that has a style keeps it, for the new one looks
   * the same)
   */
  context = get_window_context ();
  g_assert_nonnull (gtk_style_context_get_section (context, "color"));
  g_object_unref (context);

  gtk_window_set_interactive_debugging (FALSE);
}

int
main (int argc, char *argv[])
{
  gtk_init (NULL, NULL);
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/cssprovider/section-in-load-from-data", test_section_in_load_from_data);
  g_test_add_func ("/cssprovider/section-in-style-property", test_section_in_style_property);
  g_test_add_func ("/cssprovider/load-nonexisting-file", test_section_load_nonexisting_file);
  g_test_add_func ("/cssprovider/builtin-theme-loaded-once", test_builtin_theme_loaded_once);
  g_test_add_func ("/cssprovider/builtin-theme-changed-in-load", test_builtin_theme_changed_in_load);
  g_test_add_func ("/cssprovider/builtin-theme-inspected", test_builtin_theme_inspected);

  return g_test_run ();
}
