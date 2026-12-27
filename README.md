# 微光史莱姆 / Slime Instead!

[`v0.2.2`](https://github.com/zll11080711-afk/SlimeInstead/tree/v0.2.2) · [与 v0.2.0 比较 / Compare](https://github.com/zll11080711-afk/SlimeInstead/compare/v0.2.0...v0.2.2) · [插件清单 / Descriptor](SlimeInstead.uplugin) · [MIT](LICENSE) · [FICSIT](https://ficsit.app/mod/SlimeInstead)

开启游戏内置的「蜘蛛恐惧症模式」后，发光史莱姆会替换猫猫头。关闭这个选项时，看到的仍是原版蜘蛛。

Glowing slimes replace the cat images in the built-in Arachnophobia Mode. With that option off, the original creatures remain visible.

## 自 v0.2.0 以来 / Since v0.2.0

效果只影响装了模组的玩家。队友可以保留各自的显示设置，史莱姆资源缺失时会保留游戏原有的猫猫头。  
Only players who install the mod see its effects. Teammates keep their own display settings. Missing slime assets leave the original cat images in place.

0.2.2 沿用 0.2.1 的程序代码，重做脚步、蓄跳、扑跳、落地等八种声音。三种体型各有自己的音高。声音资源单独分发。  
Version 0.2.2 retains the 0.2.1 native code and revises eight sounds including footsteps, jumps and landings. Each size has its own pitch. Sound assets are distributed separately.

## 版本与测试 / Version and testing

| 项目 / Item | 范围 / Scope |
| --- | --- |
| 源码 / Source | `SlimeInstead` · `v0.2.2` |
| 清单声明 / Manifest | GameVersion `523335 \|\| >=588266` · SML `>=3.12.1` |
| 原生编译 / Native builds | Windows x64 · Steam + Epic · Shipping |
| 实机范围 / Playtests | Steam 单机和本机双人测试，包含仅客机安装及重连。<br>Steam single-player and local co-op checks, including guest-only installation and reconnects. |

上述游戏测试使用 Steam CL 588266 和 SML 3.12.1。本次源码核对只编译 Windows 客户端，未在 Epic 客户端或专用服务器上实测。  
Gameplay checks used Steam CL 588266 and SML 3.12.1. Source verification covered Windows client builds. Epic gameplay and dedicated servers were outside that check.

FICSIT 页面与源码标签的版本可能不同。选用安装包时请核对版本号。  
The FICSIT listing may carry a different release. Check the version before installing.

## 源码导览 / Code map

- [`SlimeInstead.cpp`](Source/SlimeInsteadRuntime/Private/SlimeInstead.cpp) — 外观与资源回退 / Visual replacement and fallback
- [`JellySounds.cpp`](Source/SlimeInsteadRuntime/Private/JellySounds.cpp) — 本地声音 / Local sounds

编译规则 / Build rules  
[`SlimeInstead.Build.cs`](Source/SlimeInstead/SlimeInstead.Build.cs) · [`SlimeInsteadRuntime.Build.cs`](Source/SlimeInsteadRuntime/SlimeInsteadRuntime.Build.cs)

## 编译 / Build

按[开发环境指南](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html)准备匹配游戏版本的 CSS Unreal Engine 和 SML 工程。将仓库放在 SML 工程之外，确保工程中没有同名插件。将 `CSS_ENGINE` 指向引擎的 `Engine` 目录，`SML_PROJECT` 指向 `FactoryGame.uproject` 文件。在仓库根目录运行以下 PowerShell 命令。

Follow the [setup guide](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html) for the matching CSS Unreal Engine and SML starter project. Keep this checkout outside the project and remove duplicate references to the same plugin from the build. Set `CSS_ENGINE` to the engine’s `Engine` directory and `SML_PROJECT` to the full path of `FactoryGame.uproject`. Run PowerShell in the repository root.

```powershell
$Engine = $env:CSS_ENGINE
$Project = $env:SML_PROJECT
$Plugin = (Resolve-Path -LiteralPath './SlimeInstead.uplugin').Path
$Spec = Get-Content -LiteralPath $Plugin -Encoding UTF8 -Raw | ConvertFrom-Json
$Modules = @($Spec.Modules | ForEach-Object { "-Module=$($_.Name)" })
foreach ($Target in 'FactoryGameSteam', 'FactoryGameEGS') {
    & "$Engine/Build/BatchFiles/Build.bat" $Target Win64 Shipping "-Project=$Project" "-Plugin=$Plugin" @Modules -BuildPluginAsLocal -NoUBTMakefiles -NoHotReloadFromIDE -WaitMutex -NoUBA -MaxParallelActions=4
    if ($LASTEXITCODE) { throw "$Target failed ($LASTEXITCODE)" }
}
```

原生模块输出到 `Binaries/Win64/`。上述命令只编译代码。游玩请使用对应版本的完整安装包。  
Compiled modules appear in `Binaries/Win64/`. These commands build native code only. Use a complete, matching distribution to play.

## 许可与资源 / License and assets

Ritian Zhao 的原创源码采用 [MIT 许可](LICENSE)。游戏、引擎、外部依赖和美术、音频资源各自遵循原有许可。  
Original code by Ritian Zhao is available under the [MIT License](LICENSE). The game, engine, external dependencies, artwork and recordings retain their respective licenses.

资源文件单独分发，参见[资源路径清单](ASSETS.md)。  
Assets are distributed separately. See the [asset inventory](ASSETS.md).
