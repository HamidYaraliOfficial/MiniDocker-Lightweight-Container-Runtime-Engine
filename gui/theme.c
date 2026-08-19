#include "theme.h"

static const char *css_light =
"window { background-color: #f3f3f3; color: #1a1a1a; }"
"headerbar { background-color: #ffffff; color: #1a1a1a; border-bottom: 1px solid #dcdcdc; }"
"notebook > header { background-color: #f9f9f9; }"
"notebook tab { padding: 8px 16px; }"
"treeview { background-color: #ffffff; color: #1a1a1a; }"
"treeview:selected { background-color: #cde4ff; color: #000000; }"
"button { background-color: #ffffff; color: #1a1a1a; border: 1px solid #c8c8c8; border-radius: 6px; padding: 6px 14px; }"
"button:hover { background-color: #e6f2ff; border-color: #0067c0; }"
"button.suggested-action { background-color: #0067c0; color: #ffffff; }"
"button.destructive-action { background-color: #c42b1c; color: #ffffff; }"
"entry, spinbutton, combobox { background-color: #ffffff; color: #1a1a1a; border: 1px solid #c8c8c8; border-radius: 4px; padding: 4px; }"
"label.status-ok { color: #107c10; }"
"label.status-warn { color: #9d5d00; }"
"label.status-err { color: #c42b1c; }"
"progressbar progress { background-color: #0067c0; }"
".card { background-color: #ffffff; border: 1px solid #e0e0e0; border-radius: 8px; padding: 10px; }";

static const char *css_dark =
"window { background-color: #1f1f1f; color: #f0f0f0; }"
"headerbar { background-color: #2b2b2b; color: #f0f0f0; border-bottom: 1px solid #3a3a3a; }"
"notebook > header { background-color: #242424; }"
"notebook tab { padding: 8px 16px; color: #dcdcdc; }"
"treeview { background-color: #2b2b2b; color: #f0f0f0; }"
"treeview:selected { background-color: #0067c0; color: #ffffff; }"
"button { background-color: #333333; color: #f0f0f0; border: 1px solid #4a4a4a; border-radius: 6px; padding: 6px 14px; }"
"button:hover { background-color: #3a3a3a; border-color: #4cc2ff; }"
"button.suggested-action { background-color: #4cc2ff; color: #001a26; }"
"button.destructive-action { background-color: #e05545; color: #1f1f1f; }"
"entry, spinbutton, combobox { background-color: #2b2b2b; color: #f0f0f0; border: 1px solid #4a4a4a; border-radius: 4px; padding: 4px; }"
"label.status-ok { color: #6bcf6b; }"
"label.status-warn { color: #e0b050; }"
"label.status-err { color: #e05545; }"
"progressbar progress { background-color: #4cc2ff; }"
".card { background-color: #2b2b2b; border: 1px solid #3a3a3a; border-radius: 8px; padding: 10px; }";

/* "Windows 11 Default" - Mica-like translucent look, Fluent accent blue */
static const char *css_windows =
"window { background-color: #eef3fb; color: #1a1a1a; }"
"headerbar { background-color: rgba(255,255,255,0.85); color: #1a1a1a; border-bottom: 1px solid #d6e2f0; }"
"notebook > header { background-color: rgba(255,255,255,0.6); }"
"notebook tab { padding: 8px 18px; }"
"treeview { background-color: #ffffff; color: #1a1a1a; }"
"treeview:selected { background-color: #0067c0; color: #ffffff; }"
"button { background-color: #ffffff; color: #1a1a1a; border: 1px solid #d6e2f0; border-radius: 8px; padding: 6px 16px; }"
"button:hover { background-color: #e8f1fc; border-color: #0067c0; }"
"button.suggested-action { background-color: #0067c0; color: #ffffff; border-radius: 8px; }"
"button.destructive-action { background-color: #c42b1c; color: #ffffff; }"
"entry, spinbutton, combobox { background-color: #ffffff; color: #1a1a1a; border: 1px solid #d6e2f0; border-radius: 6px; padding: 5px; }"
"label.status-ok { color: #107c10; }"
"label.status-warn { color: #9d5d00; }"
"label.status-err { color: #c42b1c; }"
"progressbar progress { background-color: #0067c0; }"
".card { background-color: rgba(255,255,255,0.9); border: 1px solid #d6e2f0; border-radius: 10px; padding: 12px; }";

static const char *css_red =
"window { background-color: #fff5f5; color: #3a0d0d; }"
"headerbar { background-color: #b3261e; color: #ffffff; border-bottom: 1px solid #7f1a15; }"
"notebook > header { background-color: #fbe4e2; }"
"notebook tab { padding: 8px 16px; color: #3a0d0d; }"
"treeview { background-color: #ffffff; color: #3a0d0d; }"
"treeview:selected { background-color: #e05545; color: #ffffff; }"
"button { background-color: #ffffff; color: #b3261e; border: 1px solid #e39490; border-radius: 6px; padding: 6px 14px; }"
"button:hover { background-color: #fbe4e2; border-color: #b3261e; }"
"button.suggested-action { background-color: #b3261e; color: #ffffff; }"
"button.destructive-action { background-color: #7f1a15; color: #ffffff; }"
"entry, spinbutton, combobox { background-color: #ffffff; color: #3a0d0d; border: 1px solid #e39490; border-radius: 4px; padding: 4px; }"
"label.status-ok { color: #107c10; }"
"label.status-warn { color: #9d5d00; }"
"label.status-err { color: #7f1a15; }"
"progressbar progress { background-color: #b3261e; }"
".card { background-color: #ffffff; border: 1px solid #e39490; border-radius: 8px; padding: 10px; }";

static const char *css_blue =
"window { background-color: #f2f8ff; color: #0d1b3a; }"
"headerbar { background-color: #0f4c9b; color: #ffffff; border-bottom: 1px solid #0a3a78; }"
"notebook > header { background-color: #e3edfb; }"
"notebook tab { padding: 8px 16px; color: #0d1b3a; }"
"treeview { background-color: #ffffff; color: #0d1b3a; }"
"treeview:selected { background-color: #2a7de1; color: #ffffff; }"
"button { background-color: #ffffff; color: #0f4c9b; border: 1px solid #a9c6ea; border-radius: 6px; padding: 6px 14px; }"
"button:hover { background-color: #e3edfb; border-color: #0f4c9b; }"
"button.suggested-action { background-color: #0f4c9b; color: #ffffff; }"
"button.destructive-action { background-color: #c42b1c; color: #ffffff; }"
"entry, spinbutton, combobox { background-color: #ffffff; color: #0d1b3a; border: 1px solid #a9c6ea; border-radius: 4px; padding: 4px; }"
"label.status-ok { color: #107c10; }"
"label.status-warn { color: #9d5d00; }"
"label.status-err { color: #c42b1c; }"
"progressbar progress { background-color: #0f4c9b; }"
".card { background-color: #ffffff; border: 1px solid #a9c6ea; border-radius: 8px; padding: 10px; }";

const char *theme_get_css(md_theme_t theme) {
    switch (theme) {
        case THEME_LIGHT:   return css_light;
        case THEME_DARK:    return css_dark;
        case THEME_WINDOWS: return css_windows;
        case THEME_RED:     return css_red;
        case THEME_BLUE:    return css_blue;
        default:            return css_light;
    }
}

const char *theme_name_key(md_theme_t theme) {
    switch (theme) {
        case THEME_LIGHT:   return "light";
        case THEME_DARK:    return "dark";
        case THEME_WINDOWS: return "windows11";
        case THEME_RED:     return "red";
        case THEME_BLUE:    return "blue";
        default:            return "light";
    }
}
