# CMCLauncher Harmony

<p align="center">
  <img src="AppScope/resources/base/media/app_icon.png" alt="CMCLauncher Harmony" width="192" height="192">
</p>

<p align="center">
  CMCLauncher 的 HarmonyOS NEXT 原生启动器实验版本
</p>

<p align="center">
  <a href="https://github.com/CMCLauncher-Dev/CMCLauncher-Harmony/actions/workflows/harmony-clt.yml"><img src="https://img.shields.io/github/actions/workflow/status/ylh440104/CMCLauncher-Harmony/harmony-clt.yml?branch=main&label=HarmonyOS%20Release%20build" alt="Build status"></a>
  <a href="https://github.com/CMCLauncher-Dev/CMCLauncher-Harmony/releases"><img src="https://img.shields.io/github/v/release/ylh440104/CMCLauncher-Harmony?display_name=tag" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/platform-HarmonyOS%20NEXT-0A59F7" alt="HarmonyOS NEXT">
  <img src="https://img.shields.io/badge/license-GPL--3.0--only-blue" alt="GPL-3.0-only">
</p>

CMCLauncher Harmony 是面向 HarmonyOS NEXT 的 Minecraft Java Edition 启动器。界面使用 ArkTS/ArkUI，游戏运行时由 CMCL native 组件提供 JVM、LWJGL、GLFW、图形、输入与音频支持。

> **状态：实验性开发中。** 当前 Release 为未签名 HAP。CI 构建成功仅表示工程成功编译，不代表已在零售设备上完成签名、安装或实际进入游戏验证。

## 下载

- [CMCLauncher Harmony Releases](https://github.com/CMCLauncher-Dev/CMCLauncher-Harmony/releases)
- [源码仓库](https://github.com/CMCLauncher-Dev/CMCLauncher-Harmony)
- [AtomGit 镜像仓库](https://atomgit.com/poplarff/CMCLauncher-Harmony)
- [OpenJDK 运行时 Release](https://github.com/CMCLauncher-Dev/CMCLauncher-Harmony/releases/tag/jdk-runtimes)

`v0.1.2` Release 中的 HAP 文件名为 `CMCLauncher-Harmony-0.1.2-unsigned.hap`。该包未签名，需要在 DevEco Studio 中配置签名后才能安装到普通设备。JDK ZIP 单独放在 `jdk-runtimes` Release 中，不存入 Git 仓库。

## 功能

### 启动器与实例

- ArkUI 首页、版本页、设置页、模组浏览页和游戏窗口页。
- 创建、选择和删除本地 Minecraft 实例。
- 保存内存、JVM 参数、渲染器选项及当前账户。
- 游戏使用独立横屏 Ability 和 XComponent Surface。

### 账户

- 离线用户名登录。
- Microsoft 设备代码登录，使用 CMCLauncher OAuth Client ID，并执行 Xbox Live、XSTS 和 Minecraft Services 令牌交换。
- Yggdrasil 风格第三方认证服务器登录。

### 游戏与模组资源

- Minecraft 版本清单支持正式版、快照、远古 Beta、远古 Alpha 与全部版本筛选。
- 使用 BMCLAPI 获取版本清单、客户端、Maven 库及资源对象；客户端镜像下载失败时回退官方地址。
- 下载客户端 jar、libraries、asset index 和资源对象。
- 搜索 Modrinth 项目并安装兼容文件。
- 通过 CMCLauncher 使用的 MCIM CurseForge API 代理搜索并下载 CurseForge 模组。

### 原生运行时

- `runtime/cmcl/cpp`：HarmonyOS 原生运行时源码及构建入口。
- `prebuilt/`：锁定的 LWJGL、MobileGL、MobileGlues、HDC 等源码依赖与构建输入。
- `entry/libs/arm64-v8a/`：随 HAP 打包的 arm64 native 库。
- OpenAL Soft 使用锁定版本及 OHAudio 补丁。
- OpenJDK 8、17、21、25 运行包作为独立 Release 资产发布，SHA-256 记录位于 [`config/jdk-sources.json`](config/jdk-sources.json)。

## 构建

### 环境要求

- HarmonyOS command-line-tools 26.0.0.461 或兼容的 DevEco Studio 环境。
- HarmonyOS SDK API 26，包含 `sdk/default/openharmony`。
- Node.js 20、Hvigor、ohpm 和 Git submodule 支持。
- 支持 HarmonyOS native 工具链的 arm64 构建环境。

### 本地构建 release HAP

```sh
git clone --recursive https://github.com/CMCLauncher-Dev/CMCLauncher-Harmony.git
cd CMCLauncher-Harmony
ohpm install
hvigorw assembleHap --mode module -p product=default -p buildMode=release --no-daemon
```

构建产物位于 `entry/build/` 下。未配置开发者证书时生成的是未签名 HAP，不能直接安装到普通零售设备。

GitHub Actions 工作流位于 [`.github/workflows/harmony-clt.yml`](.github/workflows/harmony-clt.yml)，可在仓库 Actions 页面手动触发。工作流下载并校验 command-line-tools 分片归档、缓存工具链、检出 submodules、构建 release HAP，并上传构建 artifact。

## JDK 运行时资产

JDK 归档只放在 GitHub Release，不进入代码仓库：

| Java 版本 | Release 文件 |
|---|---|
| 8 | `jdk8-ohos-full-v4.zip` |
| 17 | `jdk17-ohos-full-v5.zip` |
| 21 | `jdk21-ohos-full-v7.zip` |
| 25 | `jdk25-ohos-full-v2.zip` |

下载地址、版本和 SHA-256 见 [`config/jdk-sources.json`](config/jdk-sources.json)。

## 目录结构

```text
AppScope/                         应用元数据与应用图标
entry/src/main/ets/               ArkTS 页面、账户、下载与启动编排
entry/src/main/cpp/               HarmonyOS native 构建入口及运行时源码
entry/src/main/resources/         HAP 资源和 LWJGL jars
entry/libs/arm64-v8a/             arm64 native 运行库
prebuilt/                         固定版本的依赖与构建材料
runtime/cmcl/                     CMCL native/Java 运行时及来源资料
config/jdk-sources.json           JDK Release 资产索引
.github/workflows/                GitHub Actions 构建工作流
```

请用 `git clone --recursive` 克隆仓库，否则 submodule 中的依赖源码不会被检出。

## 已知限制

- HAP 未签名；需要在 DevEco Studio 配置签名后安装。
- 游戏启动与图形 Surface 虽已接线，尚未在真实 HarmonyOS NEXT 设备上完成端到端验证。不同设备、Minecraft 版本和渲染器的兼容性可能不同。
- 当前游戏启动使用 Java 21；按 Minecraft 版本自动选择 JDK 尚未完成。
- Modrinth/CurseForge 当前支持搜索和单个模组文件安装，尚无依赖解析、前置检查或整合包导入。
- Microsoft 登录令牌续期、第三方 authlib-injector 启动注入，以及 Forge、NeoForge、Fabric、Quilt 安装流程仍待完善。
- 皮肤、披风、按键布局编辑、日志诊断和插件生态尚未移植完成。

## 许可与致谢

项目主体采用 GPL-3.0-only。`runtime/cmcl` 包含基于 [LZZLHY/amcl](https://github.com/LZZLHY/amcl) 的源码与运行时组件。上游文件、第三方依赖和 submodule 保留各自的版权声明、NOTICE 及许可证；分发或修改时请阅读仓库内 `LICENSE`、`NOTICE`、`CREDITS.md` 和各依赖的许可证文件。

Minecraft 是 Microsoft/Mojang 的商标。本项目与 Mojang 或 Microsoft 无关联。
