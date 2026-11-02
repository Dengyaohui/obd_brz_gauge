#pragma once
// ============================================================================
//  sim/app_sim.h —— 模拟器与"打桩层"之间的私有接口
//
//  只被 sim/ 目录使用；工程源码不包含它，所以不需要改动 main/ 下任何文件。
// ============================================================================
#include "bsp_obd_dsp/nvs_storage.h"   // nvs_user_cfg_t

#ifdef __cplusplus
extern "C" {
#endif

// 可写的配置。nvs_cfg_get() 返回的是 const 指针，但模拟器需要按命令行参数
// 改语言/默认页，所以单独暴露一个可写版本，而不是在业务代码里强转 const。
nvs_user_cfg_t *sim_cfg_mutable(void);

// esp_restart() 在模拟器里不重启芯片，而是请求退出进程
extern volatile int sim_quit_requested;

// 模拟 ui.c 里那个 1 秒定时器做的"首帧更新"：把 NVS 配置里选中的数据项
// 名称/单位/颜色/数值填进界面。页面建好之后调用一次即可。
// 参数：temp = TEMP 页，info = INFO 页。
void sim_apply_temp_page(void);
void sim_apply_info_page(void);

#ifdef __cplusplus
}
#endif
