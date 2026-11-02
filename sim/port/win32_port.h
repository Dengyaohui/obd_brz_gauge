#pragma once
// ============================================================================
//  sim/port/win32_port.h —— LVGL 在 Windows 上的显示 + 鼠标输入端口
//
//  为什么不用 SDL2：
//    * 要额外下载/分发 DLL，对"给小白同步工程"是负担；
//    * 这个模拟器只需要"一个 360×360 的窗口 + 鼠标当触摸"，Win32 GDI 完全够用，
//      而 GDI 是 Windows 自带的，零依赖。
//
//  显示：LVGL 用 16 位色（和板上 LV_COLOR_DEPTH=16 一致，颜色看起来才靠得住），
//        每次 flush 转成 32 位 BGRA 后用 StretchDIBits 放大画到窗口。
//  输入：鼠标左键 = 按下，按住移动 = 拖动。
// ============================================================================

#ifdef __cplusplus
extern "C" {
#endif

// 创建窗口并注册 LVGL display/indev。必须在本程序里最先调用。
void win32_port_init(void);

// 处理窗口消息。返回 0 表示用户关闭了窗口（主循环应退出）。
int win32_port_pump(void);

// 取一个"本帧按下的键"（虚拟键码，如 VK_RIGHT），没有则返回 0。
// 用于切换页面 / 切换语言，不占用 LVGL 的输入设备。
int win32_port_take_key(void);

void win32_port_set_title(const char *title);

// 窗口放大倍数（1~6）。创建窗口前用 win32_port_set_scale 或环境变量 SIM_SCALE 设置。
void win32_port_set_scale(int scale);
int  win32_port_scale(void);

// esp_restart() 的模拟器实现会置这个标志；主循环看到就退出
int win32_port_should_quit(void);
void win32_port_quit(void);

// 把当前整帧写成 32 位 BMP（用于 --screenshot，便于无窗口/批量检查渲染结果）。
// 返回 1 成功，0 失败。
int win32_port_save_bmp(const char *path);

#ifdef __cplusplus
}
#endif
