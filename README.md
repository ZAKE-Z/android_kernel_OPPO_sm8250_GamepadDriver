# OPPO Pad 内核：Wi-Fi 修复与手柄驱动移植

面向 OPPO Pad（OPD2101）的 `4.19.160-kona_young` 内核源码。此版本基于 ColorOS 13 内核源码，移植了 OPPO 官方 ColorOS 14 的部分 Wi-Fi 代码，以及 Linux 上游的 PlayStation、Nintendo 和 Xbox 手柄驱动，面向 ColorOS 14 使用；其他 ROM 的兼容性尚未验证。

## 源码来源

- 上游内核仓库：[youngguo18/android_kernel_OPPO_sm8250，stock/13.1](https://github.com/youngguo18/android_kernel_OPPO_sm8250/tree/stock/13.1)。
- 本次 Wi-Fi 修复参考 [OPPO 官方源码](https://github.com/oppo-source/android_kernel_modules_and_devicetree_oppo_sm8250/tree/oppo/sm8250_u_14.0.0_oslo)，OPD2101 `14.0.0.1801(CN01)`，提交 `b35ccede8b104fce7059af43bb2fd5cc3bf908ea`。
- 本次手柄驱动参考 [Linux stable v7.3.6](https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git/tag/?h=v7.3.6)：`hid-playstation`、`hid-nintendo`、`hid-microsoft` 和 `xpad`；针对 Linux 4.19 的 HID、LED、USB 等接口进行了适配。保留 `hid-sony` 对旧设备的支持，DS4 交由 `hid-playstation` 处理。

## 源码改动

使用 ColorOS 13 内核搭配 ColorOS 14 系统时，Wi-Fi 长时间串流不够稳定，因此尝试从 OPPO 官方 ColorOS 14 Wi-Fi 源码移植部分代码。修改涉及软 AP 诊断、Miracast 参数、DBR/WMA 边界检查、CSA 和扫描解析等。移植后 Wi-Fi 可以正常工作，但尚不确定这些修改能否改善长时间串流的稳定性；问题也可能与硬件有关，目前原因尚未确定。

对照过的 16 个官方 Wi-Fi 文件并非全部需要改动：例如 HAL 已有相应延迟检查；IPA 相关常量继续受条件编译保护，以兼容 QCA6390 配置。

## Root

我个人使用 Magisk 获取 Root 权限。源码中保留 KernelSU 代码，但本次构建未启用 KernelSU。

## 编译器与构建

本次构建使用：

- LineageOS 预编译 **Clang r416183b / 12.0.5**，以及同一工具链内的 **LLD 12.0.5**；`LLVM=1` 使内核使用 `ld.lld` 链接。
- LineageOS 的 **AArch64 GCC 4.9** 与 **ARM GCC 4.9** 交叉工具链作为辅助工具链；本次配置的工具前缀分别为 `aarch64-linux-gnu-` 和 `arm-linux-gnueabi-`，本地通过符号链接映射到 Android 预编译工具的原始前缀。
- 内核配置：`vendor/kona-perf_defconfig`；架构：`arm64`；输出目录：`out`。

工具链获取方式：

```bash
git clone --depth=1 https://github.com/LineageOS/android_prebuilts_clang_kernel_linux-x86_clang-r416183b.git ~/kernel/clang
git clone --depth=1 https://github.com/LineageOS/android_prebuilts_gcc_linux-x86_aarch64_aarch64-linux-android-4.9.git ~/kernel/gcc64
git clone --depth=1 https://github.com/LineageOS/android_prebuilts_gcc_linux-x86_arm_arm-linux-androideabi-4.9.git ~/kernel/gcc32
```

本次构建使用外部脚本设置上述工具链、宿主依赖与前缀映射，并执行以下主要步骤（实际构建还为 `HOSTCC` 指定了本机 sysroot 路径）：

```bash
make -j"$(nproc --all)" O=out ARCH=arm64 \
  CROSS_COMPILE=aarch64-linux-gnu- CC=clang \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  LLVM_IAS=1 LLVM=1 CROSS_COMPILE_COMPAT=arm-linux-gnueabi- \
  vendor/kona-perf_defconfig

make -j"$(nproc --all)" O=out ARCH=arm64 \
  CROSS_COMPILE=aarch64-linux-gnu- CC=clang \
  AR=llvm-ar NM=llvm-nm OBJCOPY=llvm-objcopy OBJDUMP=llvm-objdump STRIP=llvm-strip \
  LLVM_IAS=1 LLVM=1 CROSS_COMPILE_COMPAT=arm-linux-gnueabi-
```

运行前需安装 `make`、`bison`、`flex`、`zip` 等构建依赖并配置 `PATH`；仓库现有 `build.sh` 含构建环境的绝对路径，需要按实际工具链位置调整。本次实际构建还使用了本机宿主依赖与 sysroot，其他环境可能需要相应调整。

## AnyKernel 打包

仓库内置 `anykernel/` 脚本和 `anykernel/Makefile`。上面的第二条 `make` 默认目标会先生成 `Image.gz`、`dtb` 和 `dtbo.img`，再自动执行 AnyKernel 打包：将这三个文件与 `anykernel/` 的脚本及工具复制到输出目录中的临时打包目录，生成 `out/kona_young-Kernel.zip`。打包名称也可能包含 `LOCALVERSION`。

本次使用了仓库原有 AnyKernel 脚本和参数：脚本指定 `boot` 分区，关闭设备检查和模块安装，并调用 `vbmeta_disable_verification`；这些设置会影响刷入行为，请在使用前阅读 `anykernel/anykernel.sh`。

本次产物另存为 `kona_young-Kernel-WiFi14-Gamepad-v2.zip`，大小 28,830,275 字节，SHA-256：

```text
3942880bc86071a15b90ce6b92412b05a96f8d68c886788ddba96ea069f06b3f
```

ZIP 内 15 个文件已校验。用户反馈移植后 Wi-Fi 可以正常工作；长时间串流稳定性是否改善尚待验证，手柄功能的真机验证情况尚未确认。
