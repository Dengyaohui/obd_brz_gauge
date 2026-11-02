#pragma once
// ============================================================================
//  sim/stubs/sim_compat.h —— 用 -include 强制注入到每个编译单元的兼容层
//
//  为什么需要：
//    工程代码用了 strlcat()（ESP-IDF 的 newlib 里有 BSD 版本），但 Windows 的
//    UCRT 没提供，gcc 14+ 又把"隐式函数声明"当成错误，于是直接编译失败。
//
//    可选方案有三个：
//      1. 改工程源码 → 不行，模拟器的意义就是"工程代码一行不改"；
//      2. 去改每个 .c 的 include → 污染源码，同样不行；
//      3. 用 -include 强制注入一个头 + 在 stubs.c 里给实现 ← 选这个。
//
//  这里只声明，实现在 stubs.c（标准 BSD 语义）。
// ============================================================================
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// 把 src 追加到 dst 末尾，dst 总长度不超过 siz（含结尾 0）。
// 返回：期望的完整长度（与 strlcat 的 BSD 语义一致，便于判断是否被截断）。
size_t strlcat(char *dst, const char *src, size_t siz);

// 同上的"覆盖"版本。
size_t strlcpy(char *dst, const char *src, size_t siz);

#ifdef __cplusplus
}
#endif
