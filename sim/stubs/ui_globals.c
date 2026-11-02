// ============================================================================
//  sim/stubs/ui_globals.c —— 由 sim/gen_ui_stubs.py 生成，请勿手工编辑。
//
//  用弱符号兜底 ui.h 里声明、但定义在 ui.c（模拟器不编译）中的对象与回调。
//  弱定义在有强定义时会被链接器自动丢弃，所以不会和 screens/*.c 冲突。
//
//  重新生成: python sim/gen_ui_stubs.py
// ============================================================================

#include "ui.h"

#if defined(__GNUC__)
#  define SIM_WEAK __attribute__((weak))
#else
#  define SIM_WEAK
#endif

// ---- 页面 / 标签对象 ----------------------------------------------------
SIM_WEAK lv_obj_t *ui_ScreenPageLogo;
SIM_WEAK lv_obj_t *imageLogo;
SIM_WEAK lv_obj_t *ui_ScreenPageMain;
SIM_WEAK lv_obj_t *ui_ImageMainPageback;
SIM_WEAK lv_obj_t *ui_SpinnerMainPage;
SIM_WEAK lv_obj_t *ui_ArcGearNumBack;
SIM_WEAK lv_obj_t *ui_LabelGeningRpmText;
SIM_WEAK lv_obj_t *ui_LabelGeningRpmUnitText;
SIM_WEAK lv_obj_t *ui_LabelCarSpeedText;
SIM_WEAK lv_obj_t *ui_LabelCarSpeedUnitText;
SIM_WEAK lv_obj_t *ui_ContainerMainPageBottomBlock;
SIM_WEAK lv_obj_t *ui_LabelGearNumText;
SIM_WEAK lv_obj_t *ui_ContainerMainPageMlieageBlock;
SIM_WEAK lv_obj_t *ui_LabelMainMlieageText;
SIM_WEAK lv_obj_t *ui_LabelMainMieageNum;
SIM_WEAK lv_obj_t *ui_ScreenPageGear;
SIM_WEAK lv_obj_t *ui_SpinnerGearPage;
SIM_WEAK lv_obj_t *ui_GearPageArcGearNumBack;
SIM_WEAK lv_obj_t *ui_GearPageArcLabelGearNumText;
SIM_WEAK lv_obj_t *ui_ImageGearBlackEar;
SIM_WEAK lv_obj_t *ui_ScreenPageThemeGauge;
SIM_WEAK lv_obj_t *ui_ScreenPageRpm;
SIM_WEAK lv_obj_t *ui_SpinnerRpmPage;
SIM_WEAK lv_obj_t *ui_RpmPageArcRpmBack;
SIM_WEAK lv_obj_t *ui_RpmPageArcLabelRpmText;
SIM_WEAK lv_obj_t *ui_RpmPageArcLabelRpmUnit;
SIM_WEAK lv_obj_t *ui_ImageRpmBlackEar;
SIM_WEAK lv_obj_t *ui_ScreenPageSpeed;
SIM_WEAK lv_obj_t *ui_SpinnerSpeedPage;
SIM_WEAK lv_obj_t *ui_SpeedPageArcSpeedBack;
SIM_WEAK lv_obj_t *ui_SpeedPageArcLabelSpeedText;
SIM_WEAK lv_obj_t *ui_SpeedPageArcLabelSpeedUnit;
SIM_WEAK lv_obj_t *ui_ImageSpeedBlackEar;
SIM_WEAK lv_obj_t *ui_ScreenPageODBProtocal;
SIM_WEAK lv_obj_t *ui_SpinnerODBProtocalEgg;
SIM_WEAK lv_obj_t *ui_ArcPageODBProtocalBack;
SIM_WEAK lv_obj_t *ui_RollerODBProtocalChoose;
SIM_WEAK lv_obj_t *ui_ImageODBProtocalBlackEar;
SIM_WEAK lv_obj_t *ui_LabelOBDIIText;
SIM_WEAK lv_obj_t *ui_LabelSureTipText;
SIM_WEAK lv_obj_t *ui_ScreenPageEasterEgg;
SIM_WEAK lv_obj_t *ui_SpinnerEasterEgg;
SIM_WEAK lv_obj_t *ArcPageEasterEggBack;
SIM_WEAK lv_obj_t *imageEasterEgg;
SIM_WEAK lv_obj_t *ui_ImageEggBlackEar;
SIM_WEAK lv_obj_t *ui_LabelEasterEggInfo;
SIM_WEAK lv_obj_t *ui_ScreenPageBLEScan;
SIM_WEAK lv_obj_t *ui_ScreenPageOTAMode;
SIM_WEAK lv_obj_t *ui_LabelOTAModeStatus;
SIM_WEAK lv_obj_t *ui_LabelOTAModeVersion;
SIM_WEAK lv_obj_t *ui_ScreenPageTemp;
SIM_WEAK lv_obj_t *ui_LabelCoolantTempText;
SIM_WEAK lv_obj_t *ui_LabelOilTempText;
SIM_WEAK lv_obj_t *ui_LabelIntakeTempText;
SIM_WEAK lv_obj_t *ui_LabelTempValue[3];
SIM_WEAK lv_obj_t *ui_LabelTempName[3];
SIM_WEAK lv_obj_t *ui_LabelTempDot[3];
SIM_WEAK lv_obj_t *ui_ScreenPageTempCustom;
SIM_WEAK lv_obj_t *ui_ScreenPageOilPressure;
SIM_WEAK lv_obj_t *ui_LabelOilPressureText;
SIM_WEAK lv_obj_t *ui_ChartOilPressure;
SIM_WEAK lv_obj_t *ui_LabelChartTitle;
SIM_WEAK lv_obj_t *ui_ChartDot;
SIM_WEAK lv_obj_t *ui_LabelChartUnit;
SIM_WEAK lv_obj_t *ui_ScreenPageChartConfig;
SIM_WEAK lv_obj_t *ui_ScreenPageChartAlarm;
SIM_WEAK lv_obj_t *ui_ScreenPageIntro;
SIM_WEAK lv_obj_t *ui_LabelIntroWord;
SIM_WEAK lv_obj_t *ui_ScreenPageInfo;
SIM_WEAK lv_obj_t *ui_LabelInfoCLT;
SIM_WEAK lv_obj_t *ui_LabelInfoIAT;
SIM_WEAK lv_obj_t *ui_LabelInfoLoad;
SIM_WEAK lv_obj_t *ui_LabelInfoTPS;
SIM_WEAK lv_obj_t *ui_LabelInfoOil;
SIM_WEAK lv_obj_t *ui_LabelInfoValue[5];
SIM_WEAK lv_obj_t *ui_LabelInfoName[5];
SIM_WEAK lv_obj_t *ui_LabelInfoUnit[5];
SIM_WEAK lv_obj_t *ui_ScreenPageInfoCustom;
SIM_WEAK lv_obj_t *ui_ScreenPageSettings;
SIM_WEAK lv_obj_t *ui_ScreenPageOilWarn;
SIM_WEAK lv_obj_t *ui_ScreenPageRpmWarn;
SIM_WEAK lv_obj_t *ui_ScreenPageNeedle;
SIM_WEAK lv_obj_t *ui_NeedleMeter;
SIM_WEAK lv_obj_t *ui_NeedleValueLabel;
SIM_WEAK lv_obj_t *ui_NeedleNameLabel;
SIM_WEAK lv_obj_t *ui_NeedleUnitLabel;
SIM_WEAK lv_obj_t *ui_ScreenPageNeedleConfig;
SIM_WEAK lv_obj_t *ui_ScreenPageMultiGauge;
SIM_WEAK lv_obj_t *ui____initial_actions0;

// ---- 事件回调（模拟器里一律空实现）------------------------------------
SIM_WEAK void ui_event_theme_gauge_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_easter_egg_ota_button(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_ble_scan_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_temp_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_temp_custom_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_oil_pressure_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_chart_config_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_chart_alarm_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_info_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_info_custom_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_settings_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_oil_warn_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_rpm_warn_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_needle_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_needle_config_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_multi_gauge_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_logo_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_main_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_gear_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_rpm_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_speed_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_obd_prot_background(lv_event_t *e) { (void)e; }
SIM_WEAK void ui_event_easter_egg_background(lv_event_t *e) { (void)e; }
