/*
 * gtkriscostheme.c - riscos-gtk: the RISCOS theme takes the desktop's own
 * Wimp colours and Wimp sprites at start-up.
 *
 * The RISCOS theme (share/themes/RISCOS/gtk-3.0/gtk.css) is written in the
 * standard Wimp palette (@wimp0 .. @wimp15) with pictures of the RISC OS 5
 * option and radio icons, pop-up and adjuster arrows. When GTK starts on
 * RISC OS this adds a style provider just above the theme (GtkSettings
 * adds the theme at GTK_STYLE_PROVIDER_PRIORITY_SETTINGS, so this is
 * SETTINGS + 1; a program's own CSS, APPLICATION and up, still wins)
 * that
 *   - redefines @wimp0 .. @wimp15 as the desktop's Wimp colours now
 *     (Wimp_ReadPalette), so everything drawn in them follows the user's
 *     palette;
 *   - uses the Wimp's own sprites (the sprite pool, so whatever sprite set
 *     the desktop has loaded) for option icons (optoff, opton), radio icons
 *     (radiooff, radioon), the pop-up menu button (gright) and the number
 *     range adjuster arrows (left, right);
 *   - draws scroll bars with the Wimp's window border (tool) sprites, as
 *     the Wimp draws its windows' scroll bars, so they follow the desktop's
 *     theme (*ToolSprites);
 *   - makes an icon theme, "RISCOS-Wimp", of the desktop's own sprites for
 *     the icon names RISC OS has a picture for (directories, applications,
 *     file types, error box symbols), inheriting the shipped RISCOS theme
 *     (share/icons/RISCOS: Adwaita's icons for the rest, build/mkicons.py).
 * The sprites are written as PNGs to a directory in /tmp
 * (<Wimp$ScrapDir>) and removed at exit. A sprite the Wimp hasn't got
 * keeps the theme's own picture.
 *
 * *Set RISCOS_GTK_WIMP_THEME 0 turns this off (the theme as shipped);
 * RISCOS_GTK_DEBUG writes the CSS to the program's log.
 *
 * Part of GTK: LGPL version 2.1 or later. Copyright (C) 2026 Andrew Youll.
 */
#include "config.h"

#include "gtkriscostheme.h"
#include "gtkiconbar-riscos.h"
#include "gtkmenu-riscos.h"
#include "gtkcssprovider.h"
#include "gtkstylecontext.h"
#include "gtkstyleprovider.h"
#include "gtkicontheme.h"
#include "gtksettings.h"
#include "gtkbindings.h"
#include "gtkentry.h"
#include "gtktypebuiltins.h"
#include "gtkscrollbar.h"
#include "gtkscrolledwindow.h"
#include "gtkorientable.h"
#include "gtkwindow.h"
#include "gtkdialog.h"
#include "gtkbin.h"
#include "gtkrender.h"
#include "gtkwidgetpath.h"

#include "riscos/gdkriscos.h"
#include <glib/gstdio.h>
#include <stdlib.h>
#include <string.h>

static char *dir;               /* the PNGs */
/* for the Log: sprites asked for, found, written */
static int pool_asked, pool_found, tool_asked, tool_found, write_failed;
static GPtrArray *files, *subdirs;
static int icons_asked, icons_found;
static gboolean from_cache;     /* for the Log: the files were there already */

/* The theme's files are made in memory first (path within the theme's
   folder, contents), and written once: to <Choices$Write>.GTK.Theme, in a
   folder named by a checksum of them all, which later starts find and use
   as it is (writing a hundred small files, and deleting them at exit, was
   about 1.2 s of every start on a Pi 4). A different desktop (other sprites
   or colours) gives another checksum: a new folder, and the old one goes.
   Without Choices$Write: a temporary folder, deleted at exit, as before.
   CSS names the files with THEME_DIR in front until the folder is known. */
typedef struct { char *path; GBytes *data; } ThemeFile;
static GPtrArray *made;
#define THEME_DIR "@riscos-gtk-theme@"

static void
theme_file_free (gpointer p)
{
  ThemeFile *f = p;
  g_free (f->path);
  g_bytes_unref (f->data);
  g_free (f);
}

static void
add_file (const char *path, gchar *data, gsize len)
{
  ThemeFile *f = g_new (ThemeFile, 1);

  if (made == NULL)
    made = g_ptr_array_new_with_free_func (theme_file_free);
  f->path = g_strdup (path);
  f->data = g_bytes_new_take (data, len);
  g_ptr_array_add (made, f);
}

/* pb as PNG at path (in the theme's folder); TRUE if it could be made */
static gboolean
add_png (GdkPixbuf *pb, const char *path)
{
  gchar *buf;
  gsize len;

  if (!gdk_pixbuf_save_to_buffer (pb, &buf, &len, "png", NULL, "compression", "0", NULL))
    return FALSE;
  add_file (path, buf, len);
  return TRUE;
}

static void
remove_files (void)
{
  guint i;

  if (files)
    for (i = 0; i < files->len; i++)
      g_unlink (g_ptr_array_index (files, i));
  if (subdirs)
    for (i = subdirs->len; i > 0; i--)
      g_rmdir (g_ptr_array_index (subdirs, i - 1));
  if (dir)
    g_rmdir (dir);
}

/* a folder and everything in it */
static void
remove_tree (const char *path)
{
  GDir *d = g_dir_open (path, 0, NULL);
  const char *n;

  while (d && (n = g_dir_read_name (d)) != NULL)
    {
      char *p = g_build_filename (path, n, NULL);
      if (g_file_test (p, G_FILE_TEST_IS_DIR))
        remove_tree (p);
      else
        g_unlink (p);
      g_free (p);
    }
  if (d)
    g_dir_close (d);
  g_rmdir (path);
}

/* the files written in folder top (created); FALSE if one couldn't be */
static gboolean
write_files (const char *top, gboolean remember)
{
  guint i;

  for (i = 0; made && i < made->len; i++)
    {
      ThemeFile *f = g_ptr_array_index (made, i);
      char *file = g_build_filename (top, f->path, NULL);
      char *parent = g_path_get_dirname (file);
      gsize len;
      const char *data = g_bytes_get_data (f->data, &len);
      gboolean ok;

      g_mkdir_with_parents (parent, 0755);
      ok = g_file_set_contents (file, data, len, NULL);
      g_free (parent);
      if (!ok)
        {
          g_free (file);
          return FALSE;
        }
      if (remember)
        g_ptr_array_add (files, file);
      else
        g_free (file);
    }
  return TRUE;
}

/* where the files are: the folder the checksum names in Choices (written
   if it isn't there yet), else a temporary one */
static void
place_files (void)
{
  GChecksum *sum = g_checksum_new (G_CHECKSUM_SHA1);
  const char *choices = g_getenv ("Choices$Write");
  char *root = NULL, *leaf, *done;
  guint i;

  for (i = 0; made && i < made->len; i++)
    {
      ThemeFile *f = g_ptr_array_index (made, i);
      gsize len;
      const guchar *data = g_bytes_get_data (f->data, &len);
      g_checksum_update (sum, (const guchar *) f->path, strlen (f->path) + 1);
      g_checksum_update (sum, data, len);
    }
  leaf = g_strdup_printf ("riscos-gtk-%.16s", g_checksum_get_string (sum));
  g_checksum_free (sum);
  if (choices && g_strcmp0 (g_getenv ("RISCOS_GTK_THEME_CACHE"), "0") != 0)
    {
#ifdef __riscos
      root = g_strdup ("/<Choices$Write>/GTK/Theme");
      g_mkdir ("/<Choices$Write>/GTK", 0755);
#else
      root = g_build_filename (choices, "GTK", "Theme", NULL);
      {
        char *gtk = g_build_filename (choices, "GTK", NULL);
        g_mkdir (gtk, 0755);
        g_free (gtk);
      }
#endif
      g_mkdir (root, 0755);
      dir = g_build_filename (root, leaf, NULL);
      done = g_build_filename (dir, "Done", NULL);
      if (g_file_test (done, G_FILE_TEST_EXISTS))
        from_cache = TRUE;
      else
        {
          GDir *d = g_dir_open (root, 0, NULL);
          const char *n;

          /* the folders for other desktops' themes go */
          while (d && (n = g_dir_read_name (d)) != NULL)
            if (strcmp (n, leaf) != 0)
              {
                char *p = g_build_filename (root, n, NULL);
                remove_tree (p);
                g_free (p);
              }
          if (d)
            g_dir_close (d);
          remove_tree (dir);
          if (!write_files (dir, FALSE) || !g_file_set_contents (done, "", 0, NULL))
            {
              remove_tree (dir);
              g_free (dir);
              dir = NULL;
            }
        }
      g_free (done);
    }
  if (dir == NULL)
    {
      dir = g_dir_make_tmp ("riscos-gtk-XXXXXX", NULL);
      if (dir)
        {
          files = g_ptr_array_new_with_free_func (g_free);
          subdirs = g_ptr_array_new_with_free_func (g_free);
          atexit (remove_files);
          if (!write_files (dir, TRUE))
            write_failed++;
          /* the folders made, for remove_files (deepest last) */
          for (i = 0; i < files->len; i++)
            {
              char *p = g_path_get_dirname (g_ptr_array_index (files, i));
              while (strcmp (p, dir) != 0 && strlen (p) > strlen (dir))
                {
                  char *up = g_path_get_dirname (p);
                  guint j;
                  gboolean have = FALSE;
                  for (j = 0; j < subdirs->len; j++)
                    if (strcmp (g_ptr_array_index (subdirs, j), p) == 0)
                      have = TRUE;
                  if (!have)
                    g_ptr_array_insert (subdirs, 0, g_strdup (p));
                  g_free (p);
                  p = up;
                }
              g_free (p);
            }
        }
      else
        write_failed++;
    }
  g_free (root);
  g_free (leaf);
}

/* the CSS with the theme's folder in place of THEME_DIR */
static char *
place_css (char *css)
{
  char *uri, **parts, *out;

  if (dir == NULL)
    return css;
  uri = g_filename_to_uri (dir, NULL, NULL);
  if (uri == NULL)
    return css;
  parts = g_strsplit (css, THEME_DIR, -1);
  out = g_strjoinv (uri, parts);
  g_strfreev (parts);
  g_free (uri);
  g_free (css);
  return out;
}

/* Make pb (taken) as name.png, and pb2 (taken, or NULL) as name@2.png:
   the picture for GDK scale 2 (an EX0 EY0, 180 dpi, mode), twice the
   pixels. Returns the CSS image (url("...") or, with pb2,
   -gtk-scaled(url("..."), url("...@2"))) and pb's size, or NULL. */
static char *
save_png (GdkPixbuf *pb, const char *name)
{
  char *path = g_strdup_printf ("%s.png", name), *uri = NULL;

  if (add_png (pb, path))
    uri = g_strdup_printf (THEME_DIR "/%s", path);
  g_free (path);
  return uri;
}

static char *
pixbuf_uri (GdkPixbuf *pb, GdkPixbuf *pb2, const char *name, int *w, int *h)
{
  char *u1, *u2 = NULL, *css;

  if (pb == NULL)
    {
      if (pb2)
        g_object_unref (pb2);
      return NULL;
    }
  u1 = save_png (pb, name);
  if (u1 == NULL)
    write_failed++;
  if (u1 && pb2)
    {
      char *n2 = g_strconcat (name, "@2", NULL);
      u2 = save_png (pb2, n2);
      g_free (n2);
    }
  *w = gdk_pixbuf_get_width (pb);
  *h = gdk_pixbuf_get_height (pb);
  g_object_unref (pb);
  if (pb2)
    g_object_unref (pb2);
  if (u1 == NULL)
    return NULL;
  css = u2 ? g_strdup_printf ("-gtk-scaled(url(\"%s\"), url(\"%s\"))", u1, u2)
           : g_strdup_printf ("url(\"%s\")", u1);
  g_free (u1);
  g_free (u2);
  return css;
}

/* The second picture for GDK scale 2, or NULL at scale 1 */
static GdkPixbuf *
hires_sprite (const char *name, gboolean tool)
{
  if (gdk_riscos_scale_factor () != 2)
    return NULL;
  return tool ? gdk_riscos_wimp_tool_sprite_scaled (name, 2) : gdk_riscos_wimp_sprite_scaled (name, 2);
}

/* A sprite from the Wimp's sprite pool as a CSS image */
static char *
sprite_uri (const char *name, int *w, int *h)
{
  GdkPixbuf *pb = gdk_riscos_wimp_sprite (name);
  pool_asked++;
  if (pb)
    pool_found++;
  return pixbuf_uri (pb, pb ? hires_sprite (name, FALSE) : NULL, name, w, h);
}

/* A window border (tool) sprite as a CSS image (files t_NAME.png) */
static char *
tool_uri (const char *name, int *w, int *h)
{
  char *file = g_strconcat ("t_", name, NULL);
  GdkPixbuf *pb = gdk_riscos_wimp_tool_sprite (name);
  char *uri;
  tool_asked++;
  if (pb)
    tool_found++;
  uri = pixbuf_uri (pb, pb ? hires_sprite (name, TRUE) : NULL, file, w, h);
  g_free (file);
  return uri;
}

/* One scroll bar orientation drawn with the Wimp's own window border
   sprites, as the Wimp draws a window's scroll bars (PRMs, "Naming
   Convention"): arrows (and pressed arrows), the well (end caps and a
   section repeated between them) and the slider (end caps and a middle
   section repeated). Nothing if the arrows, well or slider middle are
   missing. */
static void
scrollbar_rules (GString *css, gboolean vertical)
{
  const char *o = vertical ? "vertical" : "horizontal";
  const char *names[] = {
    vertical ? "uicon" : "licon", vertical ? "puicon" : "plicon",
    vertical ? "dicon" : "ricon", vertical ? "pdicon" : "pricon",
    vertical ? "vwelltcap" : "hwelllcap", vertical ? "vwellbcap" : "hwellrcap",
    vertical ? "vwellt" : "hwelll",
    vertical ? "vbart" : "hbarl", vertical ? "vbarb" : "hbarr", vertical ? "vbarmid" : "hbarmid",
    vertical ? "pvbart" : "phbarl", vertical ? "pvbarb" : "phbarr", vertical ? "pvbarmid" : "phbarmid",
  };
  enum { UP, PUP, DOWN, PDOWN, CAP1, CAP2, WELL, BAR1, BAR2, BARMID, PBAR1, PBAR2, PBARMID, N };
  char *u[N];
  int w[N], h[N], i, across;
  const char *start = vertical ? "top" : "left", *end = vertical ? "bottom" : "right";
  const char *rep = vertical ? "repeat-y" : "repeat-x";

  for (i = 0; i < N; i++)
    {
      w[i] = h[i] = 0;
      u[i] = tool_uri (names[i], &w[i], &h[i]);
    }
  if (!u[UP] || !u[DOWN] || !u[WELL] || !u[BARMID])
    goto out;
  across = vertical ? w[UP] : h[UP];

  /* the bar itself: the sprites draw it all (the theme's black line
     between it and the work area stays) */
  g_string_append_printf (css,
    "scrollbar.%s { background: none; %s: %dpx; }\n",
    o, vertical ? "min-width" : "min-height", across);

  /* arrows */
  g_string_append_printf (css,
    "scrollbar.%s button { min-width: %dpx; min-height: %dpx; padding: 0; border: none;"
    " background-color: transparent; background-repeat: no-repeat; background-position: center;"
    " -gtk-icon-source: none; }\n"
    "scrollbar.%s button.up { background-image: %s; }\n"
    "scrollbar.%s button.down { background-image: %s; }\n",
    o, w[UP], h[UP], o, u[UP], o, u[DOWN]);
  if (u[PUP] && u[PDOWN])
    g_string_append_printf (css,
      "scrollbar.%s button.up:active { background-image: %s; }\n"
      "scrollbar.%s button.down:active { background-image: %s; }\n",
      o, u[PUP], o, u[PDOWN]);

  /* the well (the trough): its end caps over a repeated section */
  g_string_append_printf (css, "scrollbar.%s trough { background-color: transparent;"
                          " background-image: ", o);
  if (u[CAP1] && u[CAP2])
    g_string_append_printf (css, "%s, %s, %s;"
                            " background-repeat: no-repeat, no-repeat, %s;"
                            " background-position: %s, %s, %s; }\n",
                            u[CAP1], u[CAP2], u[WELL], rep, start, end, start);
  else
    g_string_append_printf (css, "%s; background-repeat: %s; }\n", u[WELL], rep);

  /* the slider: its end caps over a repeated middle; pressed while dragged */
  g_string_append_printf (css,
    "scrollbar.%s slider { margin: 0; border: none; border-radius: 0;"
    " background-color: transparent; %s: %dpx; %s: %dpx; background-image: ",
    o, vertical ? "min-width" : "min-height", across,
    vertical ? "min-height" : "min-width",
    MAX (2 * across, (vertical ? h[BAR1] + h[BAR2] : w[BAR1] + w[BAR2]) + 2));
  if (u[BAR1] && u[BAR2])
    g_string_append_printf (css, "%s, %s, %s;"
                            " background-repeat: no-repeat, no-repeat, %s;"
                            " background-position: %s, %s, %s; }\n",
                            u[BAR1], u[BAR2], u[BARMID], rep, start, end, start);
  else
    g_string_append_printf (css, "%s; background-repeat: %s; }\n", u[BARMID], rep);
  if (u[PBAR1] && u[PBAR2] && u[PBARMID] && u[BAR1] && u[BAR2])
    g_string_append_printf (css,
      "scrollbar.%s slider:active { background-image: %s, %s, %s; }\n",
      o, u[PBAR1], u[PBAR2], u[PBARMID]);

out:
  for (i = 0; i < N; i++)
    g_free (u[i]);
}

/* Rules for a check or radio node from its off and on sprites */
static void
toggle_rules (GString *css, const char *node, const char *off, const char *on)
{
  int w0 = 0, h0 = 0, w1 = 0, h1 = 0;
  char *u0 = sprite_uri (off, &w0, &h0), *u1 = sprite_uri (on, &w1, &h1);

  if (u0 && u1)
    {
      /* RISC OS has no "mixed" icon: that state keeps the theme's picture
         (a provider above the theme wins whatever the selectors, so these
         rules must not match it) */
      g_string_append_printf (css,
        "%s { min-width: %dpx; min-height: %dpx; }\n"
        "%s:not(:indeterminate) { -gtk-icon-source: %s; }\n"
        "%s:checked:not(:indeterminate) { -gtk-icon-source: %s; }\n"
        "%s:disabled:not(:indeterminate) { -gtk-icon-source: %s; -gtk-icon-effect: dim; }\n"
        "%s:checked:disabled:not(:indeterminate) { -gtk-icon-source: %s; -gtk-icon-effect: dim; }\n",
        node, MAX (w0, w1), MAX (h0, h1), node, u0, node, u1, node, u0, node, u1);
    }
  g_free (u0);
  g_free (u1);
}

static char *
make_css (void)
{
  GString *css = g_string_new ("/* riscos-gtk: the desktop's Wimp colours and sprites */\n");
  guint32 rgb[16];
  int i, w, h;
  char *u;

  if (gdk_riscos_wimp_palette (rgb))
    for (i = 0; i < 16; i++)
      g_string_append_printf (css, "@define-color wimp%d #%06x;\n", i, rgb[i] & 0xFFFFFF);

  toggle_rules (css, "check", "optoff", "opton");
  toggle_rules (css, "radio", "radiooff", "radioon");

  /* the pop-up menu button: the Wimp's own (a whole button) */
  if ((u = sprite_uri ("gright", &w, &h)))
    {
      g_string_append_printf (css,
        "combobox arrow { min-width: %dpx; min-height: %dpx; padding: 0; border: none;"
        " background: none; -gtk-icon-source: %s; }\n"
        "combobox button.combo:checked arrow { background: none; }\n"
        "combobox:disabled arrow { -gtk-icon-source: %s; -gtk-icon-effect: dim; }\n",
        w, h, u, u);
      g_free (u);
    }

  /* number range adjusters: the Wimp's arrows in the theme's raised
     buttons (Toolbox adjusters are arrows in a 3D-bordered icon) */
  if ((u = sprite_uri ("left", &w, &h)))
    {
      g_string_append_printf (css,
        "spinbutton:not(.vertical) button.down, spinbutton:not(.vertical) button:disabled.down"
        " { background-image: %s; }\n", u);
      g_free (u);
    }
  if ((u = sprite_uri ("right", &w, &h)))
    {
      g_string_append_printf (css,
        "spinbutton:not(.vertical) button.up, spinbutton:not(.vertical) button:disabled.up"
        " { background-image: %s; }\n", u);
      g_free (u);
    }

  /* scroll bars: the Wimp's window border sprites */
  scrollbar_rules (css, TRUE);
  scrollbar_rules (css, FALSE);
  if ((u = tool_uri ("blicon", &w, &h)))
    {
      g_string_append_printf (css, "scrolledwindow junction { background-image: %s;"
                              " background-repeat: no-repeat; background-position: left top; }\n", u);
      g_free (u);
    }
  return g_string_free (css, FALSE);
}

/* ---- the icon theme of the desktop's sprites ---- */

/* GTK icon name -> Wimp sprites to try, large (34 x 34 at EIG 1) and small
   (the Filer's small icons) */
static const struct {
  const char *icon, *context;
  const char *large[3], *small[3];
} wimp_icons[] = {
  { "folder",                   "places",    { "directory" },               { "small_dir" } },
  { "folder-open",              "places",    { "directoryo", "directory" },  { "small_diro", "small_dir" } },
  { "inode-directory",          "mimetypes", { "directory" },               { "small_dir" } },
  { "application-x-executable", "mimetypes", { "file_ff8", "application" },  { "small_ff8", "small_app" } },
  { "text-x-generic",           "mimetypes", { "file_fff" },                { "small_fff" } },
  { "text-html",                "mimetypes", { "file_faf" },                { "small_faf" } },
  { "text-csv",                 "mimetypes", { "file_dfe" },                { "small_dfe" } },
  { "image-x-generic",          "mimetypes", { "file_ff9" },                { "small_ff9" } },
  { "image-png",                "mimetypes", { "file_b60" },                { "small_b60" } },
  { "image-jpeg",               "mimetypes", { "file_c85" },                { "small_c85" } },
  { "image-gif",                "mimetypes", { "file_695" },                { "small_695" } },
  { "application-pdf",          "mimetypes", { "file_adf" },                { "small_adf" } },
  { "package-x-generic",        "mimetypes", { "file_a91", "file_ddc" },     { "small_a91", "small_ddc" } },
  { "audio-x-generic",          "mimetypes", { "file_fb1" },                { "small_fb1" } },
  { "font-x-generic",           "mimetypes", { "file_ff6" },                { "small_ff6" } },
  { "application-octet-stream", "mimetypes", { "file_ffd" },                { "small_ffd" } },
  { "unknown",                  "mimetypes", { "file_xxx" },                { "small_xxx" } },
  { "drive-harddisk",           "devices",   { "harddisc" },                { NULL } },
  { "drive-removable-media",    "devices",   { "floppydisc", "floppy" },     { NULL } },
  { "media-floppy",             "devices",   { "floppydisc", "floppy" },     { NULL } },
  { "drive-optical",            "devices",   { "cddisc" },                  { NULL } },
  { "dialog-error",             "status",    { "error" },                   { NULL } },
  { "dialog-warning",           "status",    { "warning" },                 { NULL } },
  { "dialog-information",       "status",    { "information", "info" },     { NULL } },
  { "dialog-question",          "status",    { "question" },                { NULL } },
};

/* The first of names the Wimp has, written as path/icon.png */
static gboolean
wimp_icon (const char *const names[3], const char *path, const char *icon)
{
  int i;

  for (i = 0; i < 3 && names[i]; i++)
    {
      GdkPixbuf *pb = gdk_riscos_wimp_sprite (names[i]);
      char *file;

      if (pb == NULL)
        continue;
      file = g_strdup_printf ("%s/%s.png", path, icon);
      if (add_png (pb, file))
        {
          g_free (file);
          g_object_unref (pb);
          return TRUE;
        }
      write_failed++;
      g_free (file);
      g_object_unref (pb);
    }
  return FALSE;
}

/* Make icons/RISCOS-Wimp (in the theme's files); TRUE if it has any icons */
static gboolean
make_icon_theme (void)
{
  const char *theme = "icons/RISCOS-Wimp";
  char *large, *small;
  GString *idx;
  guint i;
  gboolean any = FALSE;
  const char *ctxs[] = { "places", "mimetypes", "devices", "status" };

  idx = g_string_new ("[Icon Theme]\nName=RISCOS-Wimp\n"
                      "Comment=riscos-gtk: the desktop's own sprites\n"
                      "Inherits=RISCOS,hicolor\nDirectories=");
  for (i = 0; i < G_N_ELEMENTS (ctxs); i++)
    g_string_append_printf (idx, "%slarge/%s,small/%s", i ? "," : "", ctxs[i], ctxs[i]);
  g_string_append (idx, "\n\n");
  for (i = 0; i < G_N_ELEMENTS (ctxs); i++)
    /* the Wimp's sprites are 34 pixels (large) and about 18 (small);
       GTK scales them to the size asked for */
    g_string_append_printf (idx, "[large/%s]\nSize=34\nContext=%s\nType=Threshold\nThreshold=14\n\n"
                            "[small/%s]\nSize=18\nContext=%s\nType=Threshold\nThreshold=4\n\n",
                            ctxs[i], ctxs[i], ctxs[i], ctxs[i]);
  for (i = 0; i < G_N_ELEMENTS (wimp_icons); i++)
    {
      large = g_strdup_printf ("%s/large/%s", theme, wimp_icons[i].context);
      small = g_strdup_printf ("%s/small/%s", theme, wimp_icons[i].context);
      icons_asked++;
      if (wimp_icon (wimp_icons[i].large, large, wimp_icons[i].icon) |
          (wimp_icons[i].small[0] && wimp_icon (wimp_icons[i].small, small, wimp_icons[i].icon)))
        {
          icons_found++;
          any = TRUE;
        }
      g_free (large);
      g_free (small);
    }
  {
    gsize len = idx->len;
    add_file ("icons/RISCOS-Wimp/index.theme", g_string_free (idx, FALSE), len);
  }
  return any;
}

static void
icons_init (GdkDisplay *display, gboolean any)
{
  GdkScreen *screen = gdk_display_get_default_screen (display);

  if (any && dir)
    {
      char *top = g_build_filename (dir, "icons", NULL);
      gtk_icon_theme_prepend_search_path (gtk_icon_theme_get_for_screen (screen), top);
      g_object_set (gtk_settings_get_for_screen (screen), "gtk-icon-theme-name", "RISCOS-Wimp", NULL);
      g_free (top);
    }
}

/* The size grip (gdkriscos-server.c) is drawn over the window's bottom
   right corner. A scroll bar that runs into that corner stops short of
   it, as a Wimp scroll bar stops at the Adjust Size icon: a vertical one
   gets a bottom margin, a horizontal one an end margin, so that it ends
   at the grip's edge.
   Checked after a window's scroll bars have been given their places. */
#define GRIP_MARGIN_KEY "riscos-gtk-grip-margin"
#define CLAIMED_KEY "riscos-gtk-grip-claimed"
#define STRIP_KEY "riscos-gtk-grip-strip"
#define UNSURE_KEY "riscos-gtk-grip-unsure"
#define VBARS_KEY "riscos-gtk-grip-vbars"

/* the grip's column (gdkriscos-server.c draws it there) */
static void
set_column (GtkWidget *top, int x, int width, int y)
{
  int ww = gtk_widget_get_allocated_width (top), wh = gtk_widget_get_allocated_height (top);
  int gh = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-h"));
  int *col = g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-column");

  if (col == NULL)
    {
      col = g_new0 (int, 3);
      g_object_set_data_full (G_OBJECT (top), "riscos-gtk-grip-column", col, g_free);
    }
  if (col[0] != x || col[1] != width || col[2] != y)
    {
      /* where it was and where it goes: drawn again */
      GdkRectangle old = { col[0], col[2] >= 0 ? col[2] : wh - gh, MAX (col[1], gh), gh };
      GdkRectangle now = { x, y >= 0 ? y : wh - gh, MAX (width, gh), gh };
      if (col[1] > 0)
        gdk_window_invalidate_rect (gtk_widget_get_window (top), &old, FALSE);
      col[0] = x;
      col[1] = width;
      col[2] = y;
      gdk_riscos_window_set_size_grip_place (gtk_widget_get_window (top), x, y, width);
      gdk_window_invalidate_rect (gtk_widget_get_window (top), &now, FALSE);
      (void) ww;
    }
}

/* our margin on a bar (stopping it short of the grip) */
static void
set_bar_margin (GtkWidget *bar, int want)
{
  gboolean vertical = gtk_orientable_get_orientation (GTK_ORIENTABLE (bar)) == GTK_ORIENTATION_VERTICAL;
  int ours = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (bar), GRIP_MARGIN_KEY));
  int margin = vertical ? gtk_widget_get_margin_bottom (bar) : gtk_widget_get_margin_end (bar);

  if (want == ours)
    return;
  margin = MAX (0, margin - ours + want);
  g_object_set_data (G_OBJECT (bar), GRIP_MARGIN_KEY, GINT_TO_POINTER (want));
  if (vertical)
    gtk_widget_set_margin_bottom (bar, margin);
  else
    gtk_widget_set_margin_end (bar, margin);
}

static void
fit_scrollbar (GtkWidget *bar, gpointer data)
{
  GtkWidget *top = data;
  int gw = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-w"));
  int gh = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-h"));
  int ours = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (bar), GRIP_MARGIN_KEY));
  int ww = gtk_widget_get_allocated_width (top), wh = gtk_widget_get_allocated_height (top);
  gboolean vertical = gtk_orientable_get_orientation (GTK_ORIENTABLE (bar)) == GTK_ORIENTATION_VERTICAL;
  GtkAllocation a;
  int x, y, want;

  if (!gtk_widget_get_mapped (bar) || !gtk_widget_translate_coordinates (bar, top, 0, 0, &x, &y))
    return;
  gtk_widget_get_allocation (bar, &a);
  if (a.width <= 1 && a.height <= 1)
    {
      /* not laid out yet (the window waits for its size): decide later */
      g_object_set_data (G_OBJECT (top), UNSURE_KEY, GINT_TO_POINTER (1));
      return;
    }
  if (vertical)
    {
      /* a vertical bar at the window's right edge: the grip goes in its
         column, at its foot; the lowest such bar is chosen once all
         have been seen (fit_vbars) */
      if (gw > 0 && x + a.width > ww - gw && x < ww && a.height + ours >= 3 * gh)
        {
          GPtrArray *bars = g_object_get_data (G_OBJECT (top), VBARS_KEY);
          g_object_set_data (G_OBJECT (bar), "riscos-gtk-bar-x", GINT_TO_POINTER (x));
          g_object_set_data (G_OBJECT (bar), "riscos-gtk-bar-w", GINT_TO_POINTER (a.width));
          /* where it would end without our margin */
          g_object_set_data (G_OBJECT (bar), "riscos-gtk-bar-end", GINT_TO_POINTER (y + a.height + ours));
          if (bars)
            g_ptr_array_add (bars, bar);
        }
      else
        set_bar_margin (bar, 0);
      if (g_getenv ("RISCOS_GTK_DEBUG_GRIP"))
        g_printerr ("grip:   bar v at %d,%d %dx%d (window %dx%d) ours %d\n", x, y, a.width, a.height, ww, wh, ours);
      return;
    }
  /* a horizontal bar that runs into the corner stops at the grip */
  want = gw > 0 && y + a.height > wh - gh ? x + a.width + ours - (ww - gw) : 0;
  if (want <= 0 || want > gw)
    want = 0;
  if (want > 0)
    g_object_set_data (G_OBJECT (top), CLAIMED_KEY, GINT_TO_POINTER (1));
  set_bar_margin (bar, want);
}

/* The vertical bars at the right edge: one that runs down into the
   bottom right corner takes the grip (the lowest, if there are several):
   it stops above the grip, which is at the window's foot, as the Wimp's
   Adjust Size icon is under its vertical scroll bar. A bar that ends
   above the corner (a status bar under it) doesn't: the window gets the
   strip. The others go back to their own length. */
static void
fit_vbars (GtkWidget *top)
{
  GPtrArray *bars = g_object_get_data (G_OBJECT (top), VBARS_KEY);
  int gh = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-h"));
  int wh = gtk_widget_get_allocated_height (top);
  GtkWidget *best = NULL;
  int best_end = -1;
  guint i;

  if (bars == NULL)
    return;
  for (i = 0; i < bars->len; i++)
    {
      int end = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (bars->pdata[i]), "riscos-gtk-bar-end"));
      if (end > best_end)
        {
          best_end = end;
          best = bars->pdata[i];
        }
    }
  for (i = 0; i < bars->len; i++)
    if (bars->pdata[i] != best)
      set_bar_margin (bars->pdata[i], 0);
  if (best && best_end > wh - gh)
    {
      int x = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (best), "riscos-gtk-bar-x"));
      int w = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (best), "riscos-gtk-bar-w"));
      set_bar_margin (best, best_end - (wh - gh));
      set_column (top, x, w, -1);
      g_object_set_data (G_OBJECT (top), CLAIMED_KEY, GINT_TO_POINTER (1));
      if (g_getenv ("RISCOS_GTK_DEBUG_GRIP"))
        g_printerr ("grip:   grip under the bar at x %d\n", x);
    }
  else if (best)
    set_bar_margin (best, 0);
}

/* A scrolled area in the window's bottom right corner whose vertical
   scroll bar comes and goes (GTK_POLICY_AUTOMATIC) shows it always, as a
   RISC OS window's scroll bars are always there: the grip then always
   has the bar to sit under, and the window doesn't change width (the
   strip) as the bar comes and goes. */
static void
fit_scrolled (GtkWidget *sw, GtkWidget *top)
{
  int gw = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-w"));
  int gh = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-h"));
  int ww = gtk_widget_get_allocated_width (top), wh = gtk_widget_get_allocated_height (top);
  GtkPolicyType hp, vp;
  int x, y;

  if (gw <= 0 || !gtk_widget_get_mapped (sw) ||
      !gtk_widget_translate_coordinates (sw, top, 0, 0, &x, &y))
    return;
  gtk_scrolled_window_get_policy (GTK_SCROLLED_WINDOW (sw), &hp, &vp);
  if (vp == GTK_POLICY_AUTOMATIC && x + gtk_widget_get_allocated_width (sw) > ww - gw &&
      y + gtk_widget_get_allocated_height (sw) > wh - gh &&
      gtk_widget_get_allocated_width (sw) > 4 * gw && gtk_widget_get_allocated_height (sw) > 4 * gh)
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (sw), hp, GTK_POLICY_ALWAYS);
}

static void
find_scrollbars (GtkWidget *w, gpointer top)
{
  if (GTK_IS_SCROLLED_WINDOW (w))
    fit_scrolled (w, top);
  if (GTK_IS_SCROLLBAR (w))
    fit_scrollbar (w, top);
  else if (GTK_IS_CONTAINER (w))
    gtk_container_forall (GTK_CONTAINER (w), find_scrollbars, top);
}

/* A window whose bottom right corner has no scroll bar running into it
   (no scroll bars, or one with a status bar under it) would have the
   grip over its contents. As on RISC OS, where the Adjust Size icon sits
   at the foot of the vertical scroll bar, it gets one: an empty vertical
   scroll bar (the slider filling it) down its right edge, drawn as GTK
   draws its scroll bars, the contents moved in from that edge (a margin
   on the window's child) and the grip at its foot. */
static void
render_node (GtkStyleContext *parent, GtkWidgetPath *path, const char *name, const char *klass,
             cairo_t *cr, double x, double y, double w, double h, gboolean arrow_down)
{
  GtkStyleContext *ctx = gtk_style_context_new ();
  int pos = gtk_widget_path_append_type (path, G_TYPE_NONE);

  gtk_widget_path_iter_set_object_name (path, pos, name);
  if (klass)
    gtk_widget_path_iter_add_class (path, pos, klass);
  gtk_style_context_set_path (ctx, path);
  gtk_style_context_set_parent (ctx, parent);
  gtk_style_context_set_screen (ctx, gtk_style_context_get_screen (parent));
  gtk_render_background (ctx, cr, x, y, w, h);
  gtk_render_frame (ctx, cr, x, y, w, h);
  if (klass && (strcmp (klass, "up") == 0 || strcmp (klass, "down") == 0))
    {
      double size = MIN (w, h) - 4;
      if (size > 0)
        gtk_render_arrow (ctx, cr, arrow_down ? G_PI : 0, x + (w - size) / 2, y + (h - size) / 2, size);
    }
  g_object_unref (ctx);
}

/* The strip's image: GTK's empty vertical scroll bar, sw x h */
static cairo_surface_t *
strip_image (GtkWidget *top, int sw, int h)
{
  /* at the window's scale (2 in a 180 dpi mode), as GTK draws the window */
  int sc = MAX (gtk_widget_get_scale_factor (top), 1);
  cairo_surface_t *image = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, sw * sc, h * sc);
  cairo_t *cr;

  cairo_surface_set_device_scale (image, sc, sc);
  cr = cairo_create (image);
  GtkStyleContext *bar;
  GtkWidgetPath *path, *p;
  GtkBorder border;
  double x, y, w, b;

  path = gtk_widget_path_copy (gtk_widget_get_path (top));
  gtk_widget_path_append_type (path, GTK_TYPE_SCROLLBAR);
  gtk_widget_path_iter_set_object_name (path, -1, "scrollbar");
  gtk_widget_path_iter_add_class (path, -1, "vertical");
  bar = gtk_style_context_new ();
  gtk_style_context_set_path (bar, path);
  gtk_style_context_set_parent (bar, gtk_widget_get_style_context (top));
  gtk_style_context_set_screen (bar, gtk_widget_get_screen (top));
  gtk_render_background (bar, cr, 0, 0, sw, h);
  gtk_render_frame (bar, cr, 0, 0, sw, h);
  gtk_style_context_get_border (bar, gtk_style_context_get_state (bar), &border);
  x = border.left;
  y = border.top;
  w = sw - border.left - border.right;
  h -= border.top + border.bottom;
  b = w;                                  /* square arrow buttons */
  gtk_widget_path_append_type (path, G_TYPE_NONE);
  gtk_widget_path_iter_set_object_name (path, -1, "contents");
  p = gtk_widget_path_copy (path);
  render_node (bar, p, "button", "up", cr, x, y, w, b, FALSE);
  gtk_widget_path_unref (p);
  p = gtk_widget_path_copy (path);
  render_node (bar, p, "button", "down", cr, x, y + h - b, w, b, TRUE);
  gtk_widget_path_unref (p);
  /* nothing to scroll: the slider fills the well */
  if (h > 2 * b)
    {
      p = gtk_widget_path_copy (path);
      gtk_widget_path_append_type (p, G_TYPE_NONE);
      gtk_widget_path_iter_set_object_name (p, -1, "trough");
      render_node (bar, p, "slider", NULL, cr, x, y + b, w, h - 2 * b, FALSE);
      gtk_widget_path_unref (p);
    }
  gtk_widget_path_unref (path);
  g_object_unref (bar);
  cairo_destroy (cr);
  return image;
}

/* The strip goes outside GTK's window (gdk_riscos_window_set_size_strip):
   the window's contents keep their size and place. Remade when the
   window's height changes. */
static void
fit_strip (GtkWidget *top, int gw)
{
  int strip = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), STRIP_KEY));
  int made_h = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-strip-h"));
  int gh = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), "riscos-gtk-grip-h"));
  gboolean claimed = g_object_get_data (G_OBJECT (top), CLAIMED_KEY) != NULL;
  int wh = gtk_widget_get_allocated_height (top);
  int want = gw > 0 && !claimed && !GTK_IS_DIALOG (top) && wh - gh >= 3 * gw ? gw : 0;
  GdkWindow *win = gtk_widget_get_window (top);

  if (want == strip && (want == 0 || made_h == wh))
    return;
  if (want != strip)
    {
      /* the grip moves between the window's corner and the strip: GTK
         draws the corner again, so the old one doesn't stay behind */
      int ww = gtk_widget_get_allocated_width (top);
      GdkRectangle corner = { MAX (0, ww - 2 * MAX (gw, strip)), MAX (0, wh - gh), 2 * MAX (gw, strip), gh };
      gdk_window_invalidate_rect (win, &corner, TRUE);
    }
  g_object_set_data (G_OBJECT (top), STRIP_KEY, GINT_TO_POINTER (want));
  g_object_set_data (G_OBJECT (top), "riscos-gtk-strip-h", GINT_TO_POINTER (wh));
  if (want > 0)
    {
      cairo_surface_t *image = strip_image (top, want, wh - gh);
      gdk_riscos_window_set_size_strip (win, image);
      cairo_surface_destroy (image);
    }
  else
    gdk_riscos_window_set_size_strip (win, NULL);
}

/* One look at the window's scroll bars and the corner; TRUE if the strip
   came or went */
static gboolean
grip_pass (GtkWidget *top)
{
  GdkWindow *win = gtk_widget_get_window (top);
  int gw = 0, gh = 0, before;

  if (win == NULL || !gtk_widget_get_realized (top))
    return FALSE;
  if (!gdk_riscos_window_get_size_grip (win, &gw, &gh))
    gw = gh = 0;
  g_object_set_data (G_OBJECT (top), "riscos-gtk-grip-w", GINT_TO_POINTER (gw));
  g_object_set_data (G_OBJECT (top), "riscos-gtk-grip-h", GINT_TO_POINTER (gh));
  g_object_set_data (G_OBJECT (top), CLAIMED_KEY, NULL);
  g_object_set_data (G_OBJECT (top), UNSURE_KEY, NULL);
  g_object_set_data_full (G_OBJECT (top), VBARS_KEY, g_ptr_array_new (), (GDestroyNotify) g_ptr_array_unref);
  gtk_container_forall (GTK_CONTAINER (top), find_scrollbars, top);
  if (g_object_get_data (G_OBJECT (top), UNSURE_KEY))
    {
      g_object_set_data (G_OBJECT (top), VBARS_KEY, NULL);
      return FALSE;
    }
  fit_vbars (top);
  g_object_set_data (G_OBJECT (top), VBARS_KEY, NULL);
  before = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), STRIP_KEY));
  fit_strip (top, gw);
  if (g_getenv ("RISCOS_GTK_DEBUG_GRIP"))
    g_printerr ("grip: \"%s\" %dx%d mapped %d grip %dx%d claimed %d strip %d -> %d\n",
                GTK_IS_WINDOW (top) && gtk_window_get_title (GTK_WINDOW (top)) ? gtk_window_get_title (GTK_WINDOW (top)) : "",
                gtk_widget_get_allocated_width (top), gtk_widget_get_allocated_height (top),
                gdk_window_is_visible (win), gw, gh, g_object_get_data (G_OBJECT (top), CLAIMED_KEY) != NULL,
                before, GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), STRIP_KEY)));
  return before != GPOINTER_TO_INT (g_object_get_data (G_OBJECT (top), STRIP_KEY));
}

static gboolean
grip_check (gpointer data)
{
  GtkWidget *top = data;

  g_object_set_data (G_OBJECT (top), "riscos-gtk-grip-pending", NULL);
  grip_pass (top);
  g_object_unref (top);
  return G_SOURCE_REMOVE;
}

/* A window's contents are mapped (and laid out) just before the window
   goes on the screen: look then, so a window that needs the strip opens
   with it, rather than widening once it's on the screen */
static gboolean
grip_map_hook (GSignalInvocationHint *hint, guint n, const GValue *params, gpointer data)
{
  GtkWidget *w = g_value_get_object (&params[0]);
  GtkWidget *top = w ? gtk_widget_get_parent (w) : NULL;
  GdkWindow *win;

  if (top && GTK_IS_WINDOW (top) && gtk_widget_is_toplevel (top) &&
      (win = gtk_widget_get_window (top)) && !gdk_window_is_visible (win))
    grip_pass (top);
  return TRUE;
}

static gboolean
grip_hook (GSignalInvocationHint *hint, guint n, const GValue *params, gpointer data)
{
  GtkWidget *w = g_value_get_object (&params[0]);

  if (GTK_IS_WINDOW (w) && !g_object_get_data (G_OBJECT (w), "riscos-gtk-grip-pending"))
    {
      g_object_set_data (G_OBJECT (w), "riscos-gtk-grip-pending", GINT_TO_POINTER (1));
      g_idle_add_full (G_PRIORITY_HIGH_IDLE + 10, grip_check, g_object_ref (w), NULL);
    }
  return TRUE;
}

static void
grip_init (void)
{
  if (g_strcmp0 (g_getenv ("RISCOS_GTK_SIZE_GRIP"), "0") == 0)
    return;
  g_signal_add_emission_hook (g_signal_lookup ("size-allocate", GTK_TYPE_WIDGET), 0,
                              grip_hook, NULL, NULL);
  g_signal_add_emission_hook (g_signal_lookup ("map", GTK_TYPE_WIDGET), 0,
                              grip_map_hook, NULL, NULL);
}

/* GDK clears each paint's area to the window's background before GTK
   draws, and GtkWindow then paints its own background over all of it.
   A top-level window whose drawing covers every pixel (not app-paintable,
   an opaque background, no title bar widget of the program's own, which
   GtkWindow leaves out) is marked, and GDK leaves the clear out
   (gdk/riscos/gdkwindow-riscos.c _gdk_riscos_window_paint_covers). Looked
   at again whenever the window is mapped or its style changes. */
static void
covers_mark (GtkWidget *w)
{
  GdkWindow *win;
  GtkStyleContext *ctx;
  GdkRGBA *bg = NULL;
  gboolean covers;

  if (!GTK_IS_WINDOW (w) || !gtk_widget_is_toplevel (w) || (win = gtk_widget_get_window (w)) == NULL)
    return;
  ctx = gtk_widget_get_style_context (w);
  gtk_style_context_get (ctx, gtk_style_context_get_state (ctx), "background-color", &bg, NULL);
  covers = !gtk_widget_get_app_paintable (w) && gtk_window_get_titlebar (GTK_WINDOW (w)) == NULL &&
           bg != NULL && bg->alpha >= 1.0;
  if (bg)
    gdk_rgba_free (bg);
  g_object_set_data (G_OBJECT (win), "riscos-gtk-paint-covers", covers ? GINT_TO_POINTER (1) : NULL);
}

static gboolean
covers_hook (GSignalInvocationHint *hint, guint n, const GValue *params, gpointer data)
{
  GtkWidget *w = g_value_get_object (&params[0]);

  if (w && GTK_IS_WINDOW (w))
    covers_mark (w);
  return TRUE;
}

static void
covers_init (void)
{
  g_signal_add_emission_hook (g_signal_lookup ("map", GTK_TYPE_WIDGET), 0, covers_hook, NULL, NULL);
  g_signal_add_emission_hook (g_signal_lookup ("style-updated", GTK_TYPE_WIDGET), 0, covers_hook, NULL, NULL);
}

/* The Style Guide's keys for writable icons that GTK lacks: Ctrl-U
   deletes the whole line (GtkEntry's delete-from-cursor with paragraphs
   deletes all its text) */
static void
keys_init (void)
{
  GtkBindingSet *set = gtk_binding_set_by_class (g_type_class_ref (GTK_TYPE_ENTRY));

  gtk_binding_entry_add_signal (set, GDK_KEY_u, GDK_CONTROL_MASK, "delete-from-cursor", 2,
                                GTK_TYPE_DELETE_TYPE, GTK_DELETE_PARAGRAPHS, G_TYPE_INT, 1);
}

void
_gtk_riscos_theme_init (GdkDisplay *display)
{
  static gboolean done;
  const char *env = g_getenv ("RISCOS_GTK_WIMP_THEME");
  GtkCssProvider *provider;
  GError *error = NULL;
  char *css;

  if (done || display == NULL || !GDK_IS_RISCOS_DISPLAY (display))
    return;
  done = TRUE;
  _gtk_menu_riscos_init ();   /* Menu clicks and Left Alt keys (gtkmenu-riscos.c) */
  grip_init ();
  keys_init ();
  covers_init ();   /* GDK can leave out clearing a paint (gdkwindow-riscos.c) */
  _gtk_riscos_iconbar_init (display);
  if (env && strcmp (env, "0") == 0)
    return;
  if (gdk_riscos_get_windowless ())
    {
      /* a task with no windows: none of the theme's start-up work */
      g_printerr ("riscos-gtk: theme: none (a task without windows)\n");
      return;
    }

  css = make_css ();
  {
    gboolean icons = make_icon_theme ();
    place_files ();
    css = place_css (css);
    icons_init (display, icons);
  }
  /* one line in every program's log, so a report shows what was used */
  g_printerr ("riscos-gtk: theme: Wimp colours %s; Wimp sprites %d of %d; window border sprites"
              " %d of %d; icons from sprites %d of %d; %s%s\n", strstr (css, "@define-color") ? "yes" : "no",
              pool_found, pool_asked, tool_found, tool_asked, icons_found, icons_asked,
              write_failed ? "COULDN'T WRITE the PNGs in " : from_cache ? "PNGs (there already) in " : "PNGs in ",
              dir ? dir : g_get_tmp_dir ());
  if (g_getenv ("RISCOS_GTK_DEBUG"))
    g_printerr ("riscos-gtk theme:\n%s", css);
  provider = gtk_css_provider_new ();
  if (!gtk_css_provider_load_from_data (provider, css, -1, &error))
    {
      g_printerr ("riscos-gtk: the Wimp theme CSS: %s\n", error->message);
      g_error_free (error);
    }
  else
    gtk_style_context_add_provider_for_screen (gdk_display_get_default_screen (display),
                                               GTK_STYLE_PROVIDER (provider),
                                               GTK_STYLE_PROVIDER_PRIORITY_SETTINGS + 1);
  g_object_unref (provider);
  g_free (css);
}
