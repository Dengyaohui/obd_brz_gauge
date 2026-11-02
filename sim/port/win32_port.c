// ============================================================================
//  sim/port/win32_port.c —— LVGL 的 Win32 显示/输入端口（零第三方依赖）
//
//  坐标 s_disp: 逻辑分辨率固定 360×360，与 Waveshare 1.85 圆屏一致；
//  窗口按 SCALE 放大显示，方便在电脑上看清 16/20px 的小字。
//  鼠标坐标要除以 SCALE 再喂给 LVGL。
// ============================================================================
#include "win32_port.h"

#include <windows.h>
#include <windowsx.h>   // GET_X_LPARAM / GET_Y_LPARAM
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl.h"

#define SIM_HOR_RES 360
#define SIM_VER_RES 360

// 放大倍数：1=原始大小，2=双击尺寸。命令行 --scale N 可覆盖（见 main.c）。
static int s_scale = 2;

static HWND      s_hwnd  = NULL;
static HDC       s_hdc   = NULL;
static lv_color_t s_fb[SIM_HOR_RES * SIM_VER_RES];      // LVGL 绘制缓冲（RGB565）
static uint32_t  s_bgra[SIM_HOR_RES * SIM_VER_RES];     // 转成 BGRA 后交给 GDI
static int       s_quit  = 0;
static int       s_key   = 0;

// 源码是 UTF-8，而 Windows 的 *A 系列 API 按系统 ANSI 代码页解释字节
// （简体中文机是 GBK），直接把 UTF-8 交给 SetWindowTextA 会变成"涓枃"这种乱码。
// 所以标题一律走 W 系列 API，先用本函数转成 UTF-16。
static void utf8_to_wide(const char *src, wchar_t *dst, int dst_count)
{
    dst[0] = L'\0';
    if (!src) return;
    if (MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, dst_count) <= 0) {
        dst[0] = L'\0';
    }
}

// 鼠标状态 -> LVGL 指针设备
static lv_indev_state_t s_mouse_state = LV_INDEV_STATE_RELEASED;
static lv_coord_t       s_mouse_x = 0;
static lv_coord_t       s_mouse_y = 0;

void win32_port_quit(void)          { s_quit = 1; }
int  win32_port_should_quit(void)   { return s_quit; }
void win32_port_set_scale(int s)    { if (s >= 1 && s <= 6) s_scale = s; }
int  win32_port_scale(void)         { return s_scale; }

// ---------------------------------------------------------------------------
//  RGB565 -> BGRA（BI_RGB 32bpp 的内存布局是 B,G,R,X）
// ---------------------------------------------------------------------------
static void rgb565_to_bgra(const lv_color_t *src, uint32_t *dst, int count)
{
    for (int i = 0; i < count; i++) {
        uint16_t c = (uint16_t)src[i].full;
        uint8_t r5 = (c >> 11) & 0x1F;
        uint8_t g6 = (c >> 5)  & 0x3F;
        uint8_t b5 =  c        & 0x1F;
        // 5/6 位扩展到 8 位（复制高位，保证白色是纯白而不是 0xF8）
        uint8_t r = (uint8_t)((r5 << 3) | (r5 >> 2));
        uint8_t g = (uint8_t)((g6 << 2) | (g6 >> 4));
        uint8_t b = (uint8_t)((b5 << 3) | (b5 >> 2));
        dst[i] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
}

// ---------------------------------------------------------------------------
//  LVGL flush：把脏区域转成 BGRA 后 StretchDIBits 到窗口
// ---------------------------------------------------------------------------
static void disp_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    int w = (int)(area->x2 - area->x1 + 1);
    int h = (int)(area->y2 - area->y1 + 1);

    // 1) 把这块像素拷进整帧缓冲，保证窗口重绘时画面完整
    for (int row = 0; row < h; row++) {
        int dst_index = (area->y1 + row) * SIM_HOR_RES + area->x1;
        rgb565_to_bgra(color_p + row * w, &s_bgra[dst_index], w);
    }

    // 2) 立刻画到窗口（单线程模型，这里没有撕裂风险）
    HDC hdc = GetDC(s_hwnd);
    if (hdc) {
        BITMAPINFO bmi;
        memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth       = SIM_HOR_RES;
        bmi.bmiHeader.biHeight      = -SIM_VER_RES;   // 负数 = 自上而下
        bmi.bmiHeader.biPlanes      = 1;
        bmi.bmiHeader.biBitCount    = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        int dx = area->x1 * s_scale;
        int dy = area->y1 * s_scale;
        StretchDIBits(hdc,
                      dx, dy, w * s_scale, h * s_scale,
                      area->x1, area->y1, w, h,
                      s_bgra, &bmi, DIB_RGB_COLORS, SRCCOPY);
        ReleaseDC(s_hwnd, hdc);
    }

    lv_disp_flush_ready(drv);
}

// ---------------------------------------------------------------------------
//  鼠标 -> LVGL 指针设备
// ---------------------------------------------------------------------------
static void indev_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    data->point.x = s_mouse_x;
    data->point.y = s_mouse_y;
    data->state   = s_mouse_state;
}

// ---------------------------------------------------------------------------
//  窗口过程
// ---------------------------------------------------------------------------
static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
        case WM_CLOSE:
            s_quit = 1;
            return 0;

        case WM_DESTROY:
            s_quit = 1;
            PostQuitMessage(0);
            return 0;

        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(lp) / s_scale;
            int y = GET_Y_LPARAM(lp) / s_scale;
            if (x < 0) { x = 0; }
            if (x >= SIM_HOR_RES) { x = SIM_HOR_RES - 1; }
            if (y < 0) { y = 0; }
            if (y >= SIM_VER_RES) { y = SIM_VER_RES - 1; }
            s_mouse_x = (lv_coord_t)x;
            s_mouse_y = (lv_coord_t)y;
            return 0;
        }

        case WM_LBUTTONDOWN:
            SetCapture(hwnd);
            s_mouse_state = LV_INDEV_STATE_PRESSED;
            return 0;

        case WM_LBUTTONUP:
            ReleaseCapture();
            s_mouse_state = LV_INDEV_STATE_RELEASED;
            return 0;

        case WM_KEYDOWN:
            s_key = (int)wp;
            return 0;

        case WM_GETMINMAXINFO: {
            // 不允许把窗口拖得比画面还小（GDI 缩放会难看）
            MINMAXINFO *mmi = (MINMAXINFO *)lp;
            mmi->ptMinTrackSize.x = SIM_HOR_RES * s_scale;
            mmi->ptMinTrackSize.y = SIM_VER_RES * s_scale;
            return 0;
        }

        default:
            break;
    }
    // 必须用 DefWindowProcW：窗口类是用 RegisterClassW 注册的 Unicode 窗口，
    // 而 mingw 下 `DefWindowProc` 在未定义 UNICODE 宏时等于 DefWindowProcA。
    // 用 ANSI 版处理 WM_GETTEXT 会把 UTF-16 当 ANSI 读，标题被截成 1 个字符。
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
//  初始化
// ---------------------------------------------------------------------------
void win32_port_init(void)
{
    // 控制台里打印的中文日志也是 UTF-8，要把输出代码页设成 UTF-8，
    // 否则中文日志在 GBK 控制台里显示成乱码。
    SetConsoleOutputCP(CP_UTF8);

    // 环境变量 SIM_SCALE 优先（方便不改代码就换倍数）
    const char *env = getenv("SIM_SCALE");
    if (env) {
        int v = atoi(env);
        if (v >= 1 && v <= 6) s_scale = v;
    }

    HINSTANCE hinst = GetModuleHandle(NULL);

    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc   = wnd_proc;
    wc.hInstance     = hinst;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"LVGL_SIM_WINDOW";
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassW(&wc);

    RECT rc = { 0, 0, SIM_HOR_RES * s_scale, SIM_VER_RES * s_scale };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

    s_hwnd = CreateWindowExW(0, L"LVGL_SIM_WINDOW",
                             L"OBD Gauge Sim",
                             WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             rc.right - rc.left, rc.bottom - rc.top,
                             NULL, NULL, hinst, NULL);
    if (!s_hwnd) {
        printf("ERROR: 创建窗口失败 (GetLastError=%lu)\n", (unsigned long)GetLastError());
        exit(1);
    }
    ShowWindow(s_hwnd, SW_SHOW);
    UpdateWindow(s_hwnd);

    s_hdc = GetDC(s_hwnd);

    // ---- LVGL display ----
    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, s_fb, NULL, SIM_HOR_RES * SIM_VER_RES);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = SIM_HOR_RES;
    disp_drv.ver_res  = SIM_VER_RES;
    disp_drv.flush_cb = disp_flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    // ---- LVGL 指针输入（鼠标） ----
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type    = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = indev_read_cb;
    lv_indev_drv_register(&indev_drv);
}

// ---------------------------------------------------------------------------
//  消息泵
// ---------------------------------------------------------------------------
int win32_port_pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) s_quit = 1;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return s_quit ? 0 : 1;
}

int win32_port_take_key(void)
{
    int k = s_key;
    s_key = 0;
    return k;
}

void win32_port_set_title(const char *title)
{
    if (!s_hwnd || !title) return;
    wchar_t wbuf[512];
    utf8_to_wide(title, wbuf, (int)(sizeof(wbuf) / sizeof(wbuf[0])));
    SetWindowTextW(s_hwnd, wbuf);
}

// ---------------------------------------------------------------------------
//  截图：把整帧写成 32 位 BMP
//
//  BMP 的行序是自下而上，而我们的 s_bgra 是自上而下，所以要倒着写。
//  32bpp 行宽天然 4 字节对齐，不需要补 padding。
// ---------------------------------------------------------------------------
int win32_port_save_bmp(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) {
        printf("ERROR: 无法写入 %s\n", path);
        return 0;
    }

    const int w = SIM_HOR_RES;
    const int h = SIM_VER_RES;
    const DWORD row_bytes = (DWORD)w * 4;
    const DWORD img_size  = row_bytes * (DWORD)h;

    BITMAPFILEHEADER fh;
    memset(&fh, 0, sizeof(fh));
    fh.bfType    = 0x4D42;   // 'BM'
    fh.bfOffBits = sizeof(fh) + sizeof(BITMAPINFOHEADER);
    fh.bfSize    = fh.bfOffBits + img_size;

    BITMAPINFOHEADER ih;
    memset(&ih, 0, sizeof(ih));
    ih.biSize        = sizeof(ih);
    ih.biWidth       = w;
    ih.biHeight      = h;        // 正数 = 自下而上，和我们要写的顺序一致
    ih.biPlanes      = 1;
    ih.biBitCount    = 32;
    ih.biCompression = BI_RGB;
    ih.biSizeImage   = img_size;

    fwrite(&fh, 1, sizeof(fh), f);
    fwrite(&ih, 1, sizeof(ih), f);
    for (int y = h - 1; y >= 0; y--) {
        fwrite(&s_bgra[(size_t)y * w], 1, row_bytes, f);
    }
    fclose(f);
    return 1;
}
