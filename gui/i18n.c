#include "i18n.h"
#include <string.h>

/* UTF-8 encoded strings for English, Persian (Farsi) and Chinese (Simplified) */
static const char *strings[T_COUNT][LANG_COUNT] = {
    [T_APP_TITLE]          = { "MiniDocker - Lightweight Container Engine", "موتور کانتینر سبک MiniDocker", "MiniDocker - 轻量级容器引擎" },
    [T_TAB_CONTAINERS]     = { "Containers", "کانتینرها", "容器" },
    [T_TAB_IMAGES]         = { "Images", "ایمیج‌ها", "镜像" },
    [T_TAB_MONITOR]        = { "Monitor", "مانیتور", "监控" },
    [T_TAB_LOGS]           = { "Logs", "لاگ‌ها", "日志" },
    [T_TAB_SETTINGS]       = { "Settings", "تنظیمات", "设置" },
    [T_BTN_NEW]            = { "New Container", "کانتینر جدید", "新建容器" },
    [T_BTN_START]          = { "Start", "شروع", "启动" },
    [T_BTN_STOP]           = { "Stop", "توقف", "停止" },
    [T_BTN_RESTART]        = { "Restart", "راه‌اندازی مجدد", "重启" },
    [T_BTN_PAUSE]          = { "Pause", "توقف موقت", "暂停" },
    [T_BTN_RESUME]         = { "Resume", "ادامه", "恢复" },
    [T_BTN_REMOVE]         = { "Remove", "حذف", "删除" },
    [T_BTN_REFRESH]        = { "Refresh", "بروزرسانی", "刷新" },
    [T_BTN_BUILD]          = { "Build Image", "ساخت ایمیج", "构建镜像" },
    [T_BTN_SAVE]           = { "Save", "ذخیره", "保存" },
    [T_BTN_CANCEL]         = { "Cancel", "لغو", "取消" },
    [T_BTN_APPLY]          = { "Apply", "اعمال", "应用" },
    [T_COL_ID]             = { "ID", "شناسه", "编号" },
    [T_COL_NAME]           = { "Name", "نام", "名称" },
    [T_COL_IMAGE]          = { "Image", "ایمیج", "镜像" },
    [T_COL_STATE]          = { "State", "وضعیت", "状态" },
    [T_COL_PID]            = { "PID", "شناسه پردازش", "进程号" },
    [T_COL_CPU]            = { "CPU %", "درصد CPU", "CPU 使用率" },
    [T_COL_MEM]            = { "Memory (MB)", "حافظه (MB)", "内存 (MB)" },
    [T_COL_DISK]           = { "Disk (MB)", "دیسک (MB)", "磁盘 (MB)" },
    [T_COL_UPTIME]         = { "Uptime", "مدت اجرا", "运行时间" },
    [T_LBL_NAME]           = { "Name:", "نام:", "名称:" },
    [T_LBL_IMAGE]          = { "Image:", "ایمیج:", "镜像:" },
    [T_LBL_COMMAND]        = { "Command:", "دستور:", "命令:" },
    [T_LBL_MEM_LIMIT]      = { "RAM Limit (MB):", "محدودیت RAM (مگابایت):", "内存限制 (MB):" },
    [T_LBL_CPU_LIMIT]      = { "CPU Limit (cores):", "محدودیت CPU (هسته):", "CPU 限制 (核心数):" },
    [T_LBL_DISK_LIMIT]     = { "Disk Limit (MB):", "محدودیت دیسک (مگابایت):", "磁盘限制 (MB):" },
    [T_LBL_NETWORK]        = { "Enable Virtual Network", "فعال‌سازی شبکه مجازی", "启用虚拟网络" },
    [T_LBL_MOUNTS]         = { "Mounts (host:container:mode):", "مانت‌ها (میزبان:کانتینر:حالت):", "挂载 (主机:容器:模式):" },
    [T_LBL_RESTART_POLICY] = { "Restart Policy:", "سیاست راه‌اندازی مجدد:", "重启策略:" },
    [T_LBL_THEME]          = { "Theme:", "پوسته:", "主题:" },
    [T_LBL_LANGUAGE]       = { "Language:", "زبان:", "语言:" },
    [T_LBL_OPEN_HOURS]     = { "Support Hours", "ساعات پشتیبانی", "服务时间" },
    [T_LBL_OPEN_TIME]      = { "Opens at:", "زمان شروع:", "开始时间:" },
    [T_LBL_CLOSE_TIME]     = { "Closes at:", "زمان پایان:", "结束时间:" },
    [T_LBL_SLOT_DURATION]  = { "Slot duration (min):", "مدت هر نوبت (دقیقه):", "时段时长（分钟）:" },
    [T_LBL_NEXT_SLOT]      = { "Next available slot:", "نوبت بعدی:", "下一个可用时段:" },
    [T_MSG_NO_CONTAINERS]  = { "No containers yet. Click 'New Container' to create one.", "هنوز کانتینری وجود ندارد. برای ساخت، روی «کانتینر جدید» کلیک کنید.", "暂无容器。点击“新建容器”以创建。" },
    [T_MSG_CREATED]        = { "Container created successfully.", "کانتینر با موفقیت ساخته شد.", "容器创建成功。" },
    [T_MSG_CONFIRM_REMOVE] = { "Are you sure you want to remove this container?", "آیا از حذف این کانتینر مطمئن هستید؟", "确定要删除此容器吗？" },
    [T_THEME_LIGHT]        = { "Light", "روشن", "浅色" },
    [T_THEME_DARK]         = { "Dark", "تیره", "深色" },
    [T_THEME_WINDOWS]      = { "Windows 11 Default", "پیش‌فرض ویندوز 11", "Windows 11 默认" },
    [T_THEME_RED]          = { "Red", "قرمز", "红色" },
    [T_THEME_BLUE]         = { "Blue", "آبی", "蓝色" },
    [T_STATUS_READY]       = { "Ready", "آماده", "就绪" },
};

const char *i18n_get(md_lang_t lang, md_str_id_t id) {
    if (lang < 0 || lang >= LANG_COUNT || id < 0 || id >= T_COUNT) return "";
    const char *s = strings[id][lang];
    return s ? s : strings[id][LANG_EN];
}

int i18n_is_rtl(md_lang_t lang) {
    return lang == LANG_FA; /* Persian is RTL; English and Chinese are LTR */
}

const char *i18n_lang_name(md_lang_t lang) {
    switch (lang) {
        case LANG_EN: return "English";
        case LANG_FA: return "فارسی";
        case LANG_ZH: return "中文";
        default: return "?";
    }
}

const char *i18n_lang_code(md_lang_t lang) {
    switch (lang) {
        case LANG_EN: return "en";
        case LANG_FA: return "fa";
        case LANG_ZH: return "zh";
        default: return "en";
    }
}
