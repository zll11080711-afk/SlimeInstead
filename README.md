# 微光史莱姆 / Slime Instead!

[在 FICSIT 安装 · Install on FICSIT](https://ficsit.app/mod/SlimeInstead) · [v0.2.0 发布记录 · Release notes](https://ficsit.app/mod/SlimeInstead/version/6ApTL4vvT8pdSF) · [MIT](LICENSE)

开启游戏自带的蜘蛛恐惧症模式时，用微微发光的立体史莱姆替换猫猫头。关闭这个选项，原版蜘蛛保持原样。

With Arachnophobia Mode enabled, glowing 3D slimes replace the cat overlays. Turn the option off to keep the original Stingers.

## 版本 / Release

| 项目 / Item | 值 / Value |
| --- | --- |
| Mod Reference | `SlimeInstead` |
| 发布版本 / Version | 0.2.0 |
| 发布包平台 / Shipped targets | Steam |
| 实机验证 / Playtested | Steam Windows · CL 588266 · SML 3.12.1 · 单人 / Single-player |

## 源码导览 / Code map

- [`SlimeInstead.cpp`](Source/SlimeInstead/Private/SlimeInstead.cpp) — 模式判断和外观切换 / Mode checks and visuals
- [`JellyBell.h`](Source/SlimeInstead/Private/JellyBell.h) — 史莱姆组件 / Slime component
- [`JellySounds.cpp`](Source/SlimeInstead/Private/JellySounds.cpp) — 声音事件 / Sound events
- [`SlimeInstead.Build.cs`](Source/SlimeInstead/SlimeInstead.Build.cs) — 编译依赖 / Module dependencies

## 资源范围 / Assets

仓库只含原生代码和插件清单。完整运行时需要单独的模型、材质、图标或音频。参见[资源路径清单](ASSETS.md)。游玩请通过上方的 FICSIT 链接安装对应版本。

The native module can be compiled separately. The [asset inventory](ASSETS.md) lists the content omitted from this repository. Use the FICSIT release to play with the complete assets.

## 编译原生模块 / Build the native module

按照[开发环境指南](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html)准备与目标游戏版本匹配的 CSS Unreal Engine 和 SML 工程。本次使用 SML 3.12.1。将仓库放在 SML 工程之外，避免重复加载同名插件。

Use the [modding setup guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html) to prepare a matching CSS Unreal Engine and SML starter project. Keep this checkout outside the starter project and avoid duplicate copies of the plugin.

在仓库根目录运行 PowerShell。将前两行改为本机安装路径。  
In PowerShell, set the first two paths for your machine and run from the repository root.

```powershell
$Engine = 'C:/dev/UnrealEngine-CSS/Engine'
$Project = 'C:/dev/SatisfactoryModLoader/FactoryGame.uproject'
$Plugin = (Resolve-Path './SlimeInstead.uplugin').Path
$Target = 'FactoryGameSteam'
& "$Engine/Build/BatchFiles/Build.bat" $Target Win64 Shipping "-Project=$Project" "-Plugin=$Plugin" "-Module=SlimeInstead" -BuildPluginAsLocal -NoUBTMakefiles -NoHotReloadFromIDE -WaitMutex -NoUBA
if ($LASTEXITCODE) { throw "Build failed ($LASTEXITCODE)" }
```

Epic 的编译目标为 `FactoryGameEGS`。生成的模块在 `Binaries/Win64/` 下。编译结果与上表的发行及实机验证范围分开记录。

Set `$Target` to `FactoryGameEGS` to compile the Epic module. Look for build output under `Binaries/Win64/`. The table above records the original distribution and playtest coverage.

## 许可 / License

本仓库的原创代码使用 [MIT 许可证](LICENSE)。游戏、引擎和外部依赖各自遵循原有许可。

Original source code in this repository is available under the [MIT License](LICENSE). Satisfactory, the engine and external dependencies retain their respective licenses.
