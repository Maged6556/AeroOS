#include "core/aero_conf.h"

enum section_id {
    SECTION_NONE = 0,
    SECTION_PROFILE,
    SECTION_MODULES,
    SECTION_SECURITY,
    SECTION_ACCESSIBILITY,
    SECTION_KID,
    SECTION_FREEZE,
    SECTION_DISPLAY
};

enum key_id {
    KEY_PROFILE_NAME = 0,
    KEY_UX,
    KEY_LOCALE,
    KEY_GAME_MODE_DEFAULT,
    KEY_AGENT,
    KEY_ALIASES_WIN,
    KEY_ALIASES_MAC,
    KEY_TELEMETRY_BAR,
    KEY_DIRTY_RECTS,
    KEY_DEFAULT_DROP,
    KEY_STRICT_CAPS,
    KEY_STICKY_KEYS,
    KEY_SLOW_KEYS,
    KEY_BOUNCE_MS,
    KEY_HIGH_CONTRAST,
    KEY_VISUAL_ALERTS,
    KEY_KID_ENABLED,
    KEY_KID_SESSION_LIMIT_MIN,
    KEY_KID_SCALE_X2,
    KEY_KID_CALM_PALETTE,
    KEY_KID_LOCK_EXIT_WITH_PIN,
    KEY_FREEZE_STATE,
    KEY_FREEZE_WIPE_ON_REBOOT,
    KEY_FREEZE_DELTA_BYTES_CAP_KB,
    KEY_FREEZE_ALLOW_IN_GAME,
    KEY_DISPLAY_HDR,
    KEY_DISPLAY_HDR_NIT_PEAK,
    KEY_DISPLAY_MODE_3D,
    KEY_DISPLAY_TONEMAP,
    KEY_COUNT
};

static size_t text_len(const char *s)
{
    size_t n = 0;
    while (s[n] != '\0')
        ++n;
    return n;
}

static int span_eq(const char *s, size_t n, const char *literal)
{
    size_t i;
    if (text_len(literal) != n)
        return 0;
    for (i = 0; i < n; ++i) {
        if (s[i] != literal[i])
            return 0;
    }
    return 1;
}

static void copy_bytes(void *dst, const void *src, size_t n)
{
    size_t i;
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (i = 0; i < n; ++i)
        d[i] = s[i];
}

void aero_config_defaults(aero_config_t *out)
{
    size_t i;
    uint8_t *p;

    if (out == 0)
        return;

    p = (uint8_t *)out;
    for (i = 0; i < sizeof(*out); ++i)
        p[i] = 0;

    copy_bytes(out->profile_name, "custom", sizeof("custom"));
    copy_bytes(out->locale, "en_US", sizeof("en_US"));
    out->delta_bytes_cap_kb = 4096;
    out->dirty_rects_mode = AERO_DIRTY_AUTO;
    out->default_drop = 1;
    out->strict_caps = 1;
    out->freeze_wipe_on_reboot = 1;
    out->hdr_mode = AERO_HDR_OFF;
    out->mode_3d = AERO_3D_OFF;
    out->tonemap = AERO_TONEMAP_OFF;
    out->hdr_nit_peak = 400;
}

static void trim(const char **s, size_t *n)
{
    while (*n != 0 && (**s == ' ' || **s == '\t')) {
        ++*s;
        --*n;
    }
    while (*n != 0 && ((*s)[*n - 1] == ' ' || (*s)[*n - 1] == '\t'))
        --*n;
}

static int parse_bool(const char *s, size_t n, uint8_t *value)
{
    if (span_eq(s, n, "on")) {
        *value = 1;
        return 0;
    }
    if (span_eq(s, n, "off")) {
        *value = 0;
        return 0;
    }
    return -1;
}

static int parse_u32(const char *s, size_t n, uint32_t *value)
{
    uint32_t v = 0;
    size_t i;
    if (n == 0)
        return -1;
    for (i = 0; i < n; ++i) {
        uint32_t digit;
        if (s[i] < '0' || s[i] > '9')
            return -1;
        digit = (uint32_t)(s[i] - '0');
        if (v > (UINT32_MAX - digit) / 10u)
            return -1;
        v = v * 10u + digit;
    }
    *value = v;
    return 0;
}

static int section_from_span(const char *s, size_t n, enum section_id *section)
{
    if (span_eq(s, n, "profile")) *section = SECTION_PROFILE;
    else if (span_eq(s, n, "modules")) *section = SECTION_MODULES;
    else if (span_eq(s, n, "security")) *section = SECTION_SECURITY;
    else if (span_eq(s, n, "accessibility")) *section = SECTION_ACCESSIBILITY;
    else if (span_eq(s, n, "kid")) *section = SECTION_KID;
    else if (span_eq(s, n, "freeze")) *section = SECTION_FREEZE;
    else if (span_eq(s, n, "display")) *section = SECTION_DISPLAY;
    else return -1;
    return 0;
}

static int key_from_span(enum section_id section, const char *s, size_t n,
                         enum key_id *key)
{
#define KEY_MATCH(name, id) if (span_eq(s, n, name)) { *key = id; return 0; }
    switch (section) {
    case SECTION_PROFILE:
        KEY_MATCH("name", KEY_PROFILE_NAME)
        KEY_MATCH("ux", KEY_UX)
        KEY_MATCH("locale", KEY_LOCALE)
        KEY_MATCH("game_mode_default", KEY_GAME_MODE_DEFAULT)
        break;
    case SECTION_MODULES:
        KEY_MATCH("agent", KEY_AGENT)
        KEY_MATCH("aliases_win", KEY_ALIASES_WIN)
        KEY_MATCH("aliases_mac", KEY_ALIASES_MAC)
        KEY_MATCH("telemetry_bar", KEY_TELEMETRY_BAR)
        KEY_MATCH("dirty_rects", KEY_DIRTY_RECTS)
        break;
    case SECTION_SECURITY:
        KEY_MATCH("default_drop", KEY_DEFAULT_DROP)
        KEY_MATCH("strict_caps", KEY_STRICT_CAPS)
        break;
    case SECTION_ACCESSIBILITY:
        KEY_MATCH("sticky_keys", KEY_STICKY_KEYS)
        KEY_MATCH("slow_keys", KEY_SLOW_KEYS)
        KEY_MATCH("bounce_ms", KEY_BOUNCE_MS)
        KEY_MATCH("high_contrast", KEY_HIGH_CONTRAST)
        KEY_MATCH("visual_alerts", KEY_VISUAL_ALERTS)
        break;
    case SECTION_KID:
        KEY_MATCH("enabled", KEY_KID_ENABLED)
        KEY_MATCH("session_limit_min", KEY_KID_SESSION_LIMIT_MIN)
        KEY_MATCH("scale_x2", KEY_KID_SCALE_X2)
        KEY_MATCH("calm_palette", KEY_KID_CALM_PALETTE)
        KEY_MATCH("lock_exit_with_pin", KEY_KID_LOCK_EXIT_WITH_PIN)
        break;
    case SECTION_FREEZE:
        KEY_MATCH("state", KEY_FREEZE_STATE)
        KEY_MATCH("wipe_on_reboot", KEY_FREEZE_WIPE_ON_REBOOT)
        KEY_MATCH("delta_bytes_cap_kb", KEY_FREEZE_DELTA_BYTES_CAP_KB)
        KEY_MATCH("allow_in_game", KEY_FREEZE_ALLOW_IN_GAME)
        break;
    case SECTION_DISPLAY:
        KEY_MATCH("hdr", KEY_DISPLAY_HDR)
        KEY_MATCH("hdr_nit_peak", KEY_DISPLAY_HDR_NIT_PEAK)
        KEY_MATCH("mode_3d", KEY_DISPLAY_MODE_3D)
        KEY_MATCH("tonemap", KEY_DISPLAY_TONEMAP)
        break;
    default:
        break;
    }
#undef KEY_MATCH
    return -1;
}

static int set_value(aero_config_t *cfg, enum key_id key,
                     const char *value, size_t n)
{
    uint32_t number;
    uint8_t boolean;
    switch (key) {
    case KEY_PROFILE_NAME: {
        size_t i;
        if (n == 0 || n >= sizeof(cfg->profile_name)) return -1;
        for (i = 0; i < n; ++i) {
            char c = value[i];
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-')) return -1;
        }
        copy_bytes(cfg->profile_name, value, n);
        cfg->profile_name[n] = '\0';
        return 0;
    }
    case KEY_UX:
        return span_eq(value, n, "aero") ? 0 : -1;
    case KEY_LOCALE:
        if (span_eq(value, n, "en_US")) copy_bytes(cfg->locale, "en_US", sizeof("en_US"));
        else if (span_eq(value, n, "ar_EG")) copy_bytes(cfg->locale, "ar_EG", sizeof("ar_EG"));
        else return -1;
        return 0;
    case KEY_GAME_MODE_DEFAULT:
        if (parse_u32(value, n, &number) != 0 || number > 1u) return -1;
        cfg->game_mode_default = (uint8_t)number;
        return 0;
    case KEY_AGENT:
        return parse_bool(value, n, &cfg->agent_enabled);
    case KEY_ALIASES_WIN:
        return parse_bool(value, n, &cfg->aliases_win);
    case KEY_ALIASES_MAC:
        return parse_bool(value, n, &cfg->aliases_mac);
    case KEY_TELEMETRY_BAR:
        return parse_bool(value, n, &cfg->telemetry_bar);
    case KEY_DIRTY_RECTS:
        if (span_eq(value, n, "off")) cfg->dirty_rects_mode = AERO_DIRTY_OFF;
        else if (span_eq(value, n, "on")) cfg->dirty_rects_mode = AERO_DIRTY_ON;
        else if (span_eq(value, n, "auto")) cfg->dirty_rects_mode = AERO_DIRTY_AUTO;
        else return -1;
        return 0;
    case KEY_DEFAULT_DROP:
        if (parse_bool(value, n, &boolean) != 0 || boolean == 0) return -1;
        cfg->default_drop = 1;
        return 0;
    case KEY_STRICT_CAPS:
        if (parse_bool(value, n, &boolean) != 0 || boolean == 0) return -1;
        cfg->strict_caps = 1;
        return 0;
    case KEY_STICKY_KEYS:
        return parse_bool(value, n, &cfg->sticky_keys);
    case KEY_SLOW_KEYS:
        return parse_bool(value, n, &cfg->slow_keys);
    case KEY_BOUNCE_MS:
        if (parse_u32(value, n, &number) != 0 || number > UINT16_MAX) return -1;
        cfg->bounce_ms = (uint16_t)number;
        return 0;
    case KEY_HIGH_CONTRAST:
        return parse_bool(value, n, &cfg->high_contrast);
    case KEY_VISUAL_ALERTS:
        return parse_bool(value, n, &cfg->visual_alerts);
    case KEY_KID_ENABLED:
        return parse_bool(value, n, &cfg->kid_enabled);
    case KEY_KID_SESSION_LIMIT_MIN:
        if (parse_u32(value, n, &cfg->kid_session_limit_min) != 0) return -1;
        return 0;
    case KEY_KID_SCALE_X2:
        return parse_bool(value, n, &cfg->kid_scale_x2);
    case KEY_KID_CALM_PALETTE:
        return parse_bool(value, n, &cfg->kid_calm_palette);
    case KEY_KID_LOCK_EXIT_WITH_PIN:
        return parse_bool(value, n, &cfg->kid_lock_exit_with_pin);
    case KEY_FREEZE_STATE:
        if (span_eq(value, n, "off")) cfg->freeze_state = AERO_CONFIG_FREEZE_OFF;
        else if (span_eq(value, n, "armed")) cfg->freeze_state = AERO_CONFIG_FREEZE_ARMED;
        else if (span_eq(value, n, "thawed")) cfg->freeze_state = AERO_CONFIG_FREEZE_THAWED;
        else return -1;
        return 0;
    case KEY_FREEZE_WIPE_ON_REBOOT:
        return parse_bool(value, n, &cfg->freeze_wipe_on_reboot);
    case KEY_FREEZE_DELTA_BYTES_CAP_KB:
        if (parse_u32(value, n, &number) != 0 || number == 0 ||
            number > AERO_CONF_MAX_DELTA_KB) return -1;
        cfg->delta_bytes_cap_kb = number;
        return 0;
    case KEY_FREEZE_ALLOW_IN_GAME:
        return parse_bool(value, n, &cfg->freeze_allow_in_game);
    case KEY_DISPLAY_HDR:
        if (span_eq(value, n, "off")) cfg->hdr_mode = AERO_HDR_OFF;
        else if (span_eq(value, n, "hdr10")) cfg->hdr_mode = AERO_HDR_HDR10;
        else if (span_eq(value, n, "auto")) cfg->hdr_mode = AERO_HDR_AUTO;
        else return -1;
        return 0;
    case KEY_DISPLAY_HDR_NIT_PEAK:
        if (parse_u32(value, n, &number) != 0 || number == 0 || number > UINT16_MAX) return -1;
        cfg->hdr_nit_peak = (uint16_t)number;
        return 0;
    case KEY_DISPLAY_MODE_3D:
        if (span_eq(value, n, "off")) cfg->mode_3d = AERO_3D_OFF;
        else if (span_eq(value, n, "virtio-3d")) cfg->mode_3d = AERO_3D_VIRTIO;
        else if (span_eq(value, n, "external")) cfg->mode_3d = AERO_3D_EXTERNAL;
        else return -1;
        return 0;
    case KEY_DISPLAY_TONEMAP:
        if (span_eq(value, n, "off")) cfg->tonemap = AERO_TONEMAP_OFF;
        else if (span_eq(value, n, "reinhard")) cfg->tonemap = AERO_TONEMAP_REINHARD;
        else if (span_eq(value, n, "aces")) cfg->tonemap = AERO_TONEMAP_ACES;
        else return -1;
        return 0;
    default:
        return -1;
    }
}

static int parse_line(aero_config_t *cfg, enum section_id *section,
                      uint64_t *seen, const char *line, size_t n)
{
    const char *eq;
    size_t i, left, right;
    enum key_id key;

    for (i = 0; i < n && line[i] != '#'; ++i) { }
    n = i;
    trim(&line, &n);
    if (n == 0)
        return 0;

    if (line[0] == '[') {
        if (n < 3 || line[n - 1] != ']') return -1;
        ++line;
        n -= 2;
        trim(&line, &n);
        return section_from_span(line, n, section);
    }

    if (*section == SECTION_NONE)
        return -1;
    eq = 0;
    for (i = 0; i < n; ++i) {
        if (line[i] == '=') { eq = line + i; break; }
    }
    if (eq == 0)
        return -1;
    left = (size_t)(eq - line);
    right = n - left - 1;
    {
        const char *key_text = line;
        const char *value_text = eq + 1;
        trim(&key_text, &left);
        trim(&value_text, &right);
        if (key_from_span(*section, key_text, left, &key) != 0)
            return -1;
        if ((*seen & (1ull << (unsigned)key)) != 0)
            return -1;
        if (set_value(cfg, key, value_text, right) != 0)
            return -1;
    }
    *seen |= 1ull << (unsigned)key;
    return 0;
}

int aero_conf_parse(const char *data, size_t length, aero_config_t *out)
{
    aero_config_t parsed;
    enum section_id section = SECTION_NONE;
    uint64_t seen = 0;
    size_t pos = 0;

    if (out == 0)
        return -1;
    aero_config_defaults(out);
    if (data == 0 && length != 0)
        return -1;
    if (length > AERO_CONF_MAX_BYTES)
        return -1;
    if (length == 0)
        return 0;
    aero_config_defaults(&parsed);

    while (pos < length) {
        size_t start = pos;
        while (pos < length && data[pos] != '\n' && data[pos] != '\r') {
            if (data[pos] == '\0')
                return -1;
            ++pos;
        }
        if (parse_line(&parsed, &section, &seen, data + start, pos - start) != 0)
            return -1;
        if (pos < length && data[pos] == '\r') ++pos;
        if (pos < length && data[pos] == '\n') ++pos;
    }

    if (section == SECTION_NONE)
        return -1;
    copy_bytes(out, &parsed, sizeof(parsed));
    return 0;
}
