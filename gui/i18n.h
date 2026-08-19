#ifndef MD_I18N_H
#define MD_I18N_H

typedef enum {
    LANG_EN = 0,
    LANG_FA,
    LANG_ZH,
    LANG_COUNT
} md_lang_t;

typedef enum {
    T_APP_TITLE = 0,
    T_TAB_CONTAINERS,
    T_TAB_IMAGES,
    T_TAB_MONITOR,
    T_TAB_LOGS,
    T_TAB_SETTINGS,
    T_BTN_NEW,
    T_BTN_START,
    T_BTN_STOP,
    T_BTN_RESTART,
    T_BTN_PAUSE,
    T_BTN_RESUME,
    T_BTN_REMOVE,
    T_BTN_REFRESH,
    T_BTN_BUILD,
    T_BTN_SAVE,
    T_BTN_CANCEL,
    T_BTN_APPLY,
    T_COL_ID,
    T_COL_NAME,
    T_COL_IMAGE,
    T_COL_STATE,
    T_COL_PID,
    T_COL_CPU,
    T_COL_MEM,
    T_COL_DISK,
    T_COL_UPTIME,
    T_LBL_NAME,
    T_LBL_IMAGE,
    T_LBL_COMMAND,
    T_LBL_MEM_LIMIT,
    T_LBL_CPU_LIMIT,
    T_LBL_DISK_LIMIT,
    T_LBL_NETWORK,
    T_LBL_MOUNTS,
    T_LBL_RESTART_POLICY,
    T_LBL_THEME,
    T_LBL_LANGUAGE,
    T_LBL_OPEN_HOURS,
    T_LBL_OPEN_TIME,
    T_LBL_CLOSE_TIME,
    T_LBL_SLOT_DURATION,
    T_LBL_NEXT_SLOT,
    T_MSG_NO_CONTAINERS,
    T_MSG_CREATED,
    T_MSG_CONFIRM_REMOVE,
    T_THEME_LIGHT,
    T_THEME_DARK,
    T_THEME_WINDOWS,
    T_THEME_RED,
    T_THEME_BLUE,
    T_STATUS_READY,
    T_COUNT
} md_str_id_t;

const char *i18n_get(md_lang_t lang, md_str_id_t id);
int i18n_is_rtl(md_lang_t lang);
const char *i18n_lang_name(md_lang_t lang);
const char *i18n_lang_code(md_lang_t lang);

#endif
