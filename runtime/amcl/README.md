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

上游的预编译二进制没有随源码一起放入本仓库：

```
entry/libs/arm64-v8a/*.so     约 63 MB
prebuilt/                      约 80 MB
```

这些是构建输入，需要按上游 `BUILD_SNAPSHOT.md` 的依赖准备步骤取得，或从 AMCL 的 `deps-v1` 发布页下载后放到对应位置。

## 接入状态

目前是源码级引入，还没有接进本工程的构建：

- `entry/src/main/cpp/CMakeLists.txt` 仍是 CMC 自己的最小 native 桥
- `entry/src/main/ets/service/RuntimeBridge.ets` 仍调用 `libcmc_runtime.so`

下一步需要把 `runtime/amcl/cpp/CMakeLists.txt` 作为主构建脚本，补齐 `libs` 与 `prebuilt`，并按 AMCL 的 napi 接口重写启动编排。这一步必须在装有 HarmonyOS SDK 的环境里迭代，无法在纯源码环境完成。
