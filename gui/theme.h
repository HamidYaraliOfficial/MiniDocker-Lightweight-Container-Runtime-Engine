#ifndef MD_THEME_H
#define MD_THEME_H

typedef enum {
    THEME_LIGHT = 0,
    THEME_DARK,
    THEME_WINDOWS,
    THEME_RED,
    THEME_BLUE,
    THEME_COUNT
} md_theme_t;

const char *theme_get_css(md_theme_t theme);
const char *theme_name_key(md_theme_t theme);

#endif
