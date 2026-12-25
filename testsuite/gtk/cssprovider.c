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

/* Where the theme sets a window's color.  A theme that is loaded again has
 * new sections, and the caller's references keep the old ones' addresses.
 */
static GtkCssSection *
get_theme_section (void)
{
  GtkStyleContext *context;
  GtkWidgetPath *path;
  GtkCssSection *section;

  path = gtk_widget_path_new ();
  gtk_widget_path_append_type (path, GTK_TYPE_WINDOW);
  gtk_widget_path_iter_set_object_name (path, -1, "window");
  gtk_widget_path_iter_add_class (path, -1, GTK_STYLE_CLASS_BACKGROUND);

  context = gtk_style_context_new ();
  gtk_style_context_set_path (context, path);
  section = gtk_style_context_get_section (context, "color");
  g_assert_nonnull (section);
  gtk_css_section_ref (section);

  g_object_unref (context);
  gtk_widget_path_unref (path);

  return section;
}

static void
test_builtin_theme_loaded_once (void)
{
  GtkSettings *settings = gtk_settings_get_default ();
  GtkCssSection *light, *same, *dark, *light_again;

  g_object_set (settings,
                "gtk-theme-name", "Adwaita",
                "gtk-application-prefer-dark-theme", FALSE,
                NULL);
  light = get_theme_section ();

  /* the same values once more: the theme stays */
  g_object_set (settings,
                "gtk-theme-name", "Adwaita",
                "gtk-application-prefer-dark-theme", FALSE,
                NULL);
  same = get_theme_section ();
  g_assert_true (same == light);

  /* the other variant, and back */
  g_object_set (settings, "gtk-application-prefer-dark-theme", TRUE, NULL);
  dark = get_theme_section ();
  g_assert_true (dark != light);

  g_object_set (settings, "gtk-application-prefer-dark-theme", FALSE, NULL);
  light_again = get_theme_section ();
  g_assert_true (light_again != light);
  g_assert_true (light_again != dark);

  gtk_css_section_unref (light_again);
  gtk_css_section_unref (dark);
  gtk_css_section_unref (same);
  gtk_css_section_unref (light);
}

int
main (int argc, char *argv[])
{
  /* for the sections of test_builtin_theme_loaded_once() */
  g_setenv ("GTK_CSS_DEBUG", "1", TRUE);

  gtk_init (NULL, NULL);
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/cssprovider/section-in-load-from-data", test_section_in_load_from_data);
  g_test_add_func ("/cssprovider/section-in-style-property", test_section_in_style_property);
  g_test_add_func ("/cssprovider/load-nonexisting-file", test_section_load_nonexisting_file);
  g_test_add_func ("/cssprovider/builtin-theme-loaded-once", test_builtin_theme_loaded_once);

  return g_test_run ();
}
