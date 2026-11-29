/* PodBox native theme loading and Settings UI. GPL version 2+. */
#include "config.h"
#include "core_alloc.h"
#include "dir.h"
#include "file.h"
#include "font.h"
#include "lang.h"
#include "logfile.h"
#include "rbpaths.h"
#include "root_menu.h"
#include "draw/viewport.h"
#include "lcd.h"
#include "metadata/album_palette.h"
#include "settings/settings.h"
#include "widgets/list.h"
#include "widgets/yesno.h"
#include "native_theme_runtime.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define NATIVE_THEME_DIR ROCKBOX_DIR "/native-themes"
#define NATIVE_THEME_EXT ".podtheme"

static int current_theme;
static unsigned generation;

static bool valid_name(const char *name, size_t len)
{
    if (!len || len >= UI_THEME_NAME_MAX)
        return false;
    for (size_t i = 0; i < len; ++i)
    {
        char c = name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_'))
            return false;
    }
    return true;
}

/* The built-in theme called `name`, or -1. "plastic" is a saved name for
 * Classic. */
static int builtin_id(const char *name, size_t len)
{
    if (len == 7 && !memcmp(name, "plastic", 7))
        return UI_THEME_CLASSIC;
    for (int id = 0; id < UI_THEME_BUILTIN_COUNT; ++id)
    {
        const char *builtin = ui_theme_builtin_name(id);
        if (strlen(builtin) == len && !memcmp(builtin, name, len))
            return id;
    }
    return -1;
}

static bool allowed_builtin(int id)
{
    return id == UI_THEME_SCRIM || id == UI_THEME_FRUIT_COMPANY;
}

static bool select_theme(const char *name, bool fallback)
{
    bool name_ok = valid_name(name, strlen(name));
    int builtin = name_ok ? builtin_id(name, strlen(name)) : -1;
    bool valid = allowed_builtin(builtin);
    if (!valid && !fallback)
        return false;
    if (!valid)
        builtin = UI_THEME_FRUIT_COMPANY;
    int replacement = core_alloc_free_space(sizeof(struct ui_theme));
    if (replacement > 0)
    {
        struct ui_theme *tokens = core_get_data_pinned(replacement);
        ui_theme_builtin(tokens, builtin);
        lcd_set_glyph_palette(tokens->color, UI_COLOR_COUNT);
        core_put_data_pinned(tokens);
    }

    if (current_theme > 0)
        core_free(current_theme);
    current_theme = replacement > 0 ? replacement : 0;
    ++generation;

    return valid;
}

static const char *current_name(const char *name)
{
    return allowed_builtin(builtin_id(name, strlen(name))) ?
           name : "fruit-company";
}

void ui_theme_apply_settings(void)
{
    const char *canonical = current_name(global_settings.native_theme);
    if (strcmp(global_settings.native_theme, canonical))
        snprintf(global_settings.native_theme,
                 sizeof(global_settings.native_theme), "%s", canonical);
    select_theme(global_settings.native_theme, true);
}

bool ui_theme_set(const char *name, bool fallback)
{
    name = current_name(name);
    bool applied = select_theme(name, fallback);

    if (applied || fallback)
    {
        snprintf(global_settings.native_theme,
                 sizeof(global_settings.native_theme), "%s",
                 applied ? name : "fruit-company");
        settings_apply_display_colors();
        viewportmanager_theme_changed(THEME_STATUSBAR | THEME_UI_VIEWPORT);
        settings_save();
    }
    return applied;
}

void ui_theme_snapshot(struct ui_theme *out)
{
    if (current_theme > 0)
    {
        struct ui_theme *theme = core_get_data_pinned(current_theme);
        *out = *theme;
        core_put_data_pinned(theme);
    }
    else
        ui_theme_builtin(out, UI_THEME_FRUIT_COMPANY);
}

unsigned ui_theme_generation(void)
{
    return generation;
}

unsigned ui_theme_metric(enum ui_metric_role role)
{
    if (current_theme <= 0)
        return ui_theme_builtin_metric(role);
    struct ui_theme *theme = core_get_data_pinned(current_theme);
    unsigned value = theme->metric[role];
    core_put_data_pinned(theme);
    return value;
}

unsigned ui_theme_rgb565(enum ui_color_role role)
{
    struct ui_album_palette palette;
    album_palette_snapshot(&palette);

    uint32_t rgb;
    if (current_theme > 0)
    {
        struct ui_theme *theme = core_get_data_pinned(current_theme);
        rgb = ui_theme_color(theme, role, &palette);
        core_put_data_pinned(theme);
    }
    else
        rgb = ui_theme_color(NULL, role, &palette);
    return LCD_RGBPACK(rgb >> 16, (rgb >> 8) & 255, rgb & 255);
}

unsigned ui_theme_duration(unsigned frames)
{
    return global_settings.animations == UI_ANIMATIONS_ON ? frames : 0;
}

unsigned ui_theme_motion(enum ui_motion_role role, unsigned frames,
                         unsigned base)
{
    unsigned motion = UI_MOTION_DEFAULT;
    if (current_theme > 0)
    {
        struct ui_theme *theme = core_get_data_pinned(current_theme);
        motion = theme->motion[role];
        core_put_data_pinned(theme);
    }
    if (motion != UI_MOTION_DEFAULT && base)
        frames = (frames * motion + base / 2) / base;
    return ui_theme_duration(frames);
}

unsigned ui_theme_style(enum ui_style_role role)
{
    unsigned style = 0;
    if (current_theme > 0)
    {
        struct ui_theme *theme = core_get_data_pinned(current_theme);
        style = theme->style[role];
        core_put_data_pinned(theme);
    }
    return style;
}

bool ui_theme_ultra(void)
{
    return ui_theme_style(UI_STYLE_MOTION) == UI_MOTION_ULTRA &&
           ui_theme_duration(UI_THEME_MOTION_ONE) > 0;
}

unsigned ui_theme_easing(void)
{
    unsigned easing = UI_EASE_CUBIC;
    if (current_theme > 0)
    {
        struct ui_theme *theme = core_get_data_pinned(current_theme);
        easing = theme->easing;
        core_put_data_pinned(theme);
    }
    return easing;
}

static void theme_font_path(char *path, size_t size, const char *name, int role)
{
    if (role != UI_FONT_ICON && !strcmp(name, "11-noto-sans"))
        name = "10-noto-sans";
    snprintf(path, size, FONT_DIR "/%s.%s", name, role == UI_FONT_ICON ? "fnt" : "pbf");
}

static int load_theme_font(const char *path, enum ui_font_role role, int glyphs)
{
    /* The bundled RB12 icon face has 460 slots. Keep its complete bitmap
     * table resident so menu and chrome glyphs need no storage reads after
     * a theme switch or a font-cache miss. */
    if (role == UI_FONT_ICON &&
        !strcmp(path, FONT_DIR "/24x24-icons.fnt") && glyphs < 460)
        glyphs = 460;
    return font_load_ex(path, 0, glyphs);
}

int ui_theme_font_load(const struct ui_theme *theme, enum ui_font_role role, int glyphs)
{
    char path[sizeof(FONT_DIR "/.pbf") + UI_THEME_FONT_NAME_MAX];
    theme_font_path(path, sizeof(path), theme->font[role], role);
    return load_theme_font(path, role, glyphs);
}

void ui_theme_current_font_path(enum ui_font_role role, char *path, size_t size)
{
    if (current_theme > 0)
    {
        struct ui_theme *theme = core_get_data_pinned(current_theme);
        theme_font_path(path, size, theme->font[role], role);
        core_put_data_pinned(theme);
    }
    else
        theme_font_path(path, size, ui_theme_builtin_font(role), role);
}

int ui_theme_current_font_load(enum ui_font_role role, int glyphs)
{
    char path[UI_THEME_FONT_PATH_MAX];
    ui_theme_current_font_path(role, path, sizeof(path));
    return load_theme_font(path, role, glyphs);
}

bool ui_theme_is_builtin(enum ui_theme_builtin_id id)
{
    const char *selected = global_settings.native_theme;
    return builtin_id(selected, strlen(selected)) == (int)id;
}

static const enum ui_theme_builtin_id selectable_themes[] = {
    UI_THEME_SCRIM,
    UI_THEME_FRUIT_COMPANY,
};

static const char *theme_name(int item, void *data, char *buf, size_t len)
{
    (void)data;
    (void)buf;
    (void)len;
    static const char *const labels[] = {
        "Scrim", "Fruit Company"
    };
    return (unsigned)item < ARRAYLEN(labels) ? labels[item] : "";
}

int ui_theme_choose(void)
{
    struct simplelist_info info;
    simplelist_info_init(&info, str(LANG_NATIVE_THEME),
                         ARRAYLEN(selectable_themes), NULL);
    info.get_name = theme_name;
    if (current_theme > 0)
    {
        const char *selected = global_settings.native_theme;
        int builtin = builtin_id(selected, strlen(selected));
        for (unsigned i = 0; i < ARRAYLEN(selectable_themes); ++i)
            if ((int)selectable_themes[i] == builtin)
            {
                info.selection = i;
                break;
            }
    }
    bool to_root = simplelist_show_list(&info);
    if (!to_root && info.selection >= 0 &&
        (unsigned)info.selection < ARRAYLEN(selectable_themes))
    {
        const char *name = ui_theme_builtin_name(selectable_themes[info.selection]);
        unsigned tree = ui_theme_style(UI_STYLE_MENU_TREE);
        ui_theme_set(name, true);
        /* The menu this list was opened from is no longer the theme's */
        to_root = ui_theme_style(UI_STYLE_MENU_TREE) != tree;
    }
    return to_root ? GO_TO_ROOT : 0;
}
