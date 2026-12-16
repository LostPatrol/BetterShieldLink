# Better Shield Link / 护盾链接优化

![Better Shield Link](docs/cover.png)

When Shield Link is ready, a white outline marks teammates with depleted shields. The long-range targeting radius increases from 1 m to 3 m. Press E when prompted. Only the user needs to install it via MINT.

护盾链接可用时，破盾队友会显示白色轮廓。远距选人半径从 1 米扩大到 3 米，看到提示后按 E。仅使用者需要通过 MINT 安装。

- 携带护盾链接且主动效果可用时，为护盾耗尽的存活队友显示友军轮廓。回盾、倒地或技能进入冷却后移除本 Mod 的提示。
- 远距离选人的容错半径从 1 米增加到 3 米。将准星移向队友，看到原版提示后按交互键（默认 E）充盾。
- 沿用游戏的距离条件、视线检查、过充强度和冷却。不会自动施放。

## 游戏内对比

双端沙盒实拍。队友护盾耗尽，距离 12 米，准星向右偏约 9°。白色轮廓提示队友已破盾，能否施放以原版交互提示为准。

| Before · 未启用 | After · 启用后 |
| --- | --- |
| ![未启用时没有充盾提示](docs/before.png) | ![队友出现白色轮廓，准星上方出现充盾提示](docs/after.png) |

## 安装

将发行 ZIP 或其中的单个 Pak 通过支持 InitCave 的 MINT 加载到使用者客户端。无需 Mod Hub、脚本或额外 DLL。其他玩家不会获得本地提示。避免同时安装替换 BP_ShieldLinkComponent 的其他 Mod。

## 构建

适配 Windows Steam build 27284476。准备 UE 4.27.2、Visual Studio C++、PowerShell 7.4+、repak 和 UAssetAPI 1.1.0。设置 REPAK_EXE、UASSETAPI_DLL 和 DRG_STOCK_PAK 分别指向可执行文件、库文件和本机原版 FSD-WindowsNoEditor.pak。在仓库目录执行以下命令。

```powershell
pwsh -File ./scripts/Build-Pak.ps1
```

成品位于 dist。编辑器声明仅供构建，构建脚本会检查原版组件哈希。游戏更新导致哈希变化时需重新核对。

非官方社区项目。游戏及其资产归 Ghost Ship Games 等权利人所有。感谢 DRG Modding 社区、MINT、UAssetAPI 和 repak 的开发者。

MIT 许可仅适用于本项目原创代码。
