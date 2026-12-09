# CMCLauncher HarmonyOS

CMCLauncher 的 HarmonyOS NEXT 原生版本。界面使用 ArkTS 与 ArkUI，游戏启动依赖独立移植的 OpenJDK 与 LWJGL 兼容层。

## 当前状态

这是一个可编译的工程骨架，包含：

- 启动器主界面：主页、版本、设置三个页签
- 版本列表：从 Mojang 官方 manifest 拉取，可添加为本地实例
- 实例管理：选择、删除、持久化
- 设置：内存、JVM 参数、渲染器选择，全部写入 preferences
- 原生桥接：`libcmc_runtime.so`，提供 `runtimeVersion()` 与 `launch(json)`

还未接入的部分：

- JVM 运行时本身（OpenJDK for HarmonyOS）
- GLFW 窗口兼容层与图形后端
- 游戏文件下载与校验
- 账户与模组管理

`launch()` 目前在未安装运行时时返回 `-1001`，界面会提示 runtime not installed。

## 目录

```
AppScope/                    应用级配置与图标
entry/                       主模块
  src/main/ets/
    entryability/            UIAbility 入口
    pages/Index.ets          主界面与三个页签
    model/LauncherModel.ets  数据类型与 preferences 持久化
    service/VersionService.ets  Mojang 版本清单
    service/RuntimeBridge.ets   napi 桥接
  src/main/cpp/              native 运行时入口
```

## 构建

需要 DevEco Studio 或 HarmonyOS command-line-tools，SDK 5.0.0(12) 及以上，Hvigor 与 ohpm。

```
ohpm install
hvigorw assembleHap --mode module -p product=default
```

产物在 `entry/build/default/outputs/default/`，安装前需要签名。

## 运行时路线

原生层设计与 CMCL 相同的分层：`jvm` 负责加载 JDK 与创建 JVM，`glfw` 提供 LWJGL 需要的窗口与 EGL 兼容层，`platform` 提供窗口与图形 provider，`openal` 接 OHAudio。本仓库先固定这些接口边界，具体实现作为后续提交接入。

## 许可证

GPL-3.0-only。
