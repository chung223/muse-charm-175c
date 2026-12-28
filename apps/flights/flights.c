/*
 * 航班雷達：把韌體的「flights」裝置（muse_flights.c）抓到的飛機畫成雷達。
 * 圓心是設定的位置，上方是北。點一下螢幕換看下一架，往下滑離開。
 *
 * 編譯（在 muse-gadget-sdk/esp32 底下）：
 *   python components/muse_apps/sdk/build.py ../../apps/flights
 */
#include "../../muse-gadget-sdk/esp32/components/muse_apps/sdk/gadget.h"
#include <math.h>

GADGET_MANIFEST("{\"api\":\"1.1\",\"name\":\"flights\",\"title\":\"\xe8\x88\xaa\xe7\x8f\xad\xe9\x9b\xb7\xe9\x81\x94\","
                "\"icon\":\"star\",\"color\":\"green\",\"requires\":[\"flights\"]}");

#define MAX_AC 16
#define BG 0x03100A
#define GRID 0x0F5A32
#define DIM 0x1E8A50
#define BRIGHT 0x58F09A
#define PICK 0xFFD24A

typedef struct {
    char id[9];
    float dist, bearing, alt, speed, track;
} aircraft_t;

static int32_t canvas, dev, act_pick, w, h, cx, cy, radius;
static aircraft_t ac[MAX_AC];
static int32_t count = -1, pick, sweep;

static void unpack4(float f, char *out)
{
    uint32_t v = (uint32_t)f;
    for (int i = 3; i >= 0; i--) {
        uint32_t d = v % 37;
        v /= 37;
        out[i] = d == 0 ? 0 : d <= 26 ? (char)('A' + d - 1) : (char)('0' + d - 27);
    }
}

static char *put(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    *p = 0;
    return p;
}

static char *put_int(char *p, int32_t v)
{
    char t[12];
    int n = 0;
    if (v < 0)
        v = 0;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    while (n)
        *p++ = t[--n];
    *p = 0;
    return p;
}

static void load(void)
{
    gadget_reading_t r;
    float index[1] = {0};
    dev_call(dev, act_pick, index, sizeof index, "");
    if (dev_read(dev, &r, sizeof r) < 8) {
        count = -1;
        return;
    }
    count = (int32_t)r.v[0];
    for (int32_t i = 0; i < count && i < MAX_AC; i++) {
        if (i) {
            index[0] = (float)i;
            dev_call(dev, act_pick, index, sizeof index, "");
            if (dev_read(dev, &r, sizeof r) < 8 || (int32_t)r.v[0] <= i) {
                count = i;
                break;
            }
        }
        aircraft_t *a = &ac[i];
        a->dist = r.v[1];
        a->bearing = r.v[2];
        a->alt = r.v[3];
        a->speed = r.v[4];
        a->track = r.v[5];
        char id[9] = {0};
        unpack4(r.v[6], id);
        if (id[3])
            unpack4(r.v[7], id + 4);
        for (int k = 0; k < 9; k++)
            a->id[k] = id[k];
    }
    if (count > MAX_AC)
        count = MAX_AC;
    if (pick >= count)
        pick = 0;
}

/* 外圈代表幾公里：比最遠那架大的最小一級。 */
static int32_t range_km(void)
{
    static const int32_t steps[] = {10, 20, 40, 80, 160, 320};
    float far = 0;
    for (int32_t i = 0; i < count; i++)
        if (ac[i].dist > far)
            far = ac[i].dist;
    for (int i = 0; i < 6; i++)
        if (far <= (float)steps[i])
            return steps[i];
    return 640;
}

static void message(const char *text)
{
    cv_text(canvas, 40, cy - 14, w - 80, FONT_20, BRIGHT, TEXT_ALIGN_CENTER, text);
}

static void draw(void)
{
    const float rad = 0.0174532925f;
    char line[48], *p;
    cv_fill(canvas, BG);
    for (int32_t i = 1; i <= 3; i++)
        cv_arc(canvas, cx, cy, radius * i / 3, 1, 0, 360, GRID);
    cv_line(canvas, cx - radius, cy, cx + radius, cy, 1, GRID);
    cv_line(canvas, cx, cy - radius, cx, cy + radius, 1, GRID);
    /* 掃描線：每次重畫往前走一點 */
    float s = (float)sweep * rad;
    cv_line(canvas, cx, cy, cx + (int32_t)(sinf(s) * radius), cy - (int32_t)(cosf(s) * radius), 2, DIM);
    cv_rect(canvas, cx - 3, cy - 3, 6, 6, 3, BRIGHT);
    cv_text(canvas, cx - 20, cy - radius + 4, 40, FONT_14, DIM, TEXT_ALIGN_CENTER, "N");

    if (count == -2) {
        message("\xe5\xb0\x9a\xe6\x9c\xaa\xe8\xa8\xad\xe5\xae\x9a\xe4\xbd\x8d\xe7\xbd\xae");   /* 尚未設定位置 */
        return;
    }
    if (count < 0) {
        message("\xe8\xae\x80\xe5\x8f\x96\xe4\xb8\xad...");   /* 讀取中... */
        return;
    }
    int32_t km = range_km();
    p = put_int(line, km);
    put(p, " km");
    cv_text(canvas, cx + 6, cy + radius - 22, 80, FONT_14, DIM, TEXT_ALIGN_LEFT, line);
    if (count == 0) {
        message("\xe9\x99\x84\xe8\xbf\x91\xe6\xb2\x92\xe6\x9c\x89\xe9\xa3\x9b\xe6\xa9\x9f");   /* 附近沒有飛機 */
        return;
    }
    for (int32_t i = count - 1; i >= 0; i--) {
        const aircraft_t *a = &ac[i];
        float d = a->dist / (float)km * (float)radius, b = a->bearing * rad;
        int32_t x = cx + (int32_t)(sinf(b) * d), y = cy - (int32_t)(cosf(b) * d);
        int32_t color = i == pick ? PICK : BRIGHT;
        if (a->track < 0) {
            cv_rect(canvas, x - 4, y - 4, 8, 8, 4, color);
        } else {
            /* 一個指向機頭方向的三角形 */
            float t = a->track * rad, sn = sinf(t), cs = cosf(t);
            cv_triangle(canvas, x + (int32_t)(sn * 11), y - (int32_t)(cs * 11), x + (int32_t)(-sn * 6 + cs * 6),
                        y - (int32_t)(-cs * 6 - sn * 6), x + (int32_t)(-sn * 6 - cs * 6), y - (int32_t)(-cs * 6 + sn * 6),
                        color);
        }
        if (i == pick || count <= 6)
            cv_text(canvas, x + 10, y - 8, 90, FONT_14, color, TEXT_ALIGN_LEFT, a->id);
    }
    /* 選中那架的資料，放在下半圓 */
    const aircraft_t *a = &ac[pick];
    int32_t top = cy + radius * 2 / 5;
    cv_rect(canvas, cx - 120, top - 6, 240, 84, 14, 0x061A10);
    cv_text(canvas, cx - 120, top, 240, FONT_28, PICK, TEXT_ALIGN_CENTER, a->id);
    p = line;
    if (a->alt > 0) {
        p = put_int(p, (int32_t)a->alt);
        p = put(p, " ft  ");
    } else {
        p = put(p, "GND  ");
    }
    p = put_int(p, (int32_t)(a->speed * 1.852f));
    put(p, " km/h");
    cv_text(canvas, cx - 120, top + 34, 240, FONT_16, BRIGHT, TEXT_ALIGN_CENTER, line);
    p = put_int(line, (int32_t)(a->dist + 0.5f));
    p = put(p, " km   ");
    p = put_int(p, pick + 1);
    p = put(p, "/");
    put_int(p, count);
    cv_text(canvas, cx - 120, top + 56, 240, FONT_14, DIM, TEXT_ALIGN_CENTER, line);
}

GADGET_EXPORT(on_start) void on_start(void)
{
    w = sys_info(INFO_SCREEN_WIDTH);
    h = sys_info(INFO_SCREEN_HEIGHT);
    cx = w / 2;
    cy = h / 2;
    radius = (w < h ? w : h) / 2 - 8;
    canvas = ui_create(W_CANVAS, UI_ROOT);
    ui_set(canvas, P_WIDTH, w);
    ui_set(canvas, P_HEIGHT, h);
    dev = dev_find("flights");
    act_pick = dev > 0 ? dev_action(dev, "pick") : -1;
    sys_keep_awake(1);
    if (dev > 0 && act_pick >= 0)
        load();
    draw();
    sys_timer(1, 1000, 1);
}

GADGET_EXPORT(on_event) void on_event(int32_t type, int32_t a, int32_t b)
{
    (void)b;
    switch (type) {
    case EV_TIMER:
        sweep = (sweep + 24) % 360;
        if (dev > 0 && act_pick >= 0 && sweep % 48 == 0)
            load();   /* 每兩秒讀一次；韌體自己每 8 秒才上網抓 */
        draw();
        break;
    case EV_TOUCH_UP:
        if (count > 0) {
            pick = (pick + 1) % count;
            draw();
        }
        break;
    case EV_GESTURE:
        if (a == GESTURE_DOWN)
            sys_exit();
        break;
    case EV_BUTTON:
        if ((a == BUTTON_SECONDARY || a == BUTTON_BACK) && b == BTN_DOWN)
            sys_exit();
        break;
    }
}

GADGET_EXPORT(on_stop) void on_stop(int32_t reason)
{
    (void)reason;
    sys_keep_awake(0);
}
