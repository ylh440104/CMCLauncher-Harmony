# AMCL 原生运行时

本目录来自 [LZZLHY/amcl](https://github.com/LZZLHY/amcl)，作为 CMCLauncher HarmonyOS 的运行时基础。

- 上游版本：AMCL 1.0.8 (1001122)
- 上游快照提交：`2d114e925ab191fde276a84274d131960b487e30`
- 许可证：GPL-3.0-only，见 `NOTICE` 与 `CREDITS.md`

## 包含内容

```
cpp/         JVM 加载、GLFW 兼容层、窗口与图形 provider、输入、音频、下载
JavaApp/     Java 启动层：类加载、Forge 兼容、JarJar、OHAudio
config/      产品与运行策略
```

## 未包含内容

上游的预编译二进制已经随本仓库提供：

```
runtime/amcl/libs/arm64-v8a/*.so     约 63 MB
runtime/amcl/prebuilt/                约 80 MB
runtime/amcl/scripts/                 约 16 MB
```

仍然缺的是上游的四个 git submodule，AMCL 的 CMake 会检查它们：

```
prebuilt/hdc/muka-rust-hdc      https://github.com/Attect/muka_rust_hdc.git
prebuilt/lwjgl3/lwjgl3_src      https://github.com/LWJGL/lwjgl3.git
prebuilt/mobilegl/src           https://github.com/LZZLHY/MobileGL.git
prebuilt/mobileglues/mg_src     https://github.com/LZZLHY/MobileGlues.git
```

接入时需要按 `runtime/amcl/config` 与 `deps.lock` 里的版本把它们放到对应路径。

## 接入状态

目前是源码级引入，还没有接进本工程的构建：

- `entry/src/main/cpp/CMakeLists.txt` 仍是 CMC 自己的最小 native 桥
- `entry/src/main/ets/service/RuntimeBridge.ets` 仍调用 `libcmc_runtime.so`

下一步需要把 `runtime/amcl/cpp/CMakeLists.txt` 作为主构建脚本，补齐 `libs` 与 `prebuilt`，并按 AMCL 的 napi 接口重写启动编排。这一步必须在装有 HarmonyOS SDK 的环境里迭代，无法在纯源码环境完成。
