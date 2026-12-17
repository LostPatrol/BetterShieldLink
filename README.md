# Better Shield Link / 护盾链接优化

![Better Shield Link](docs/cover.png)

When Shield Link is ready, a white outline marks teammates with depleted shields. The first visible teammate in team order with an empty shield within 3 m of your aim line takes priority. Teammates with shield remaining keep normal targeting. Press E when prompted. Only the user needs to install it via MINT.

护盾链接可用时，破盾队友会显示白色轮廓。优先选择准星附近的破盾队友，看到提示后按 E。仅使用者需要通过 MINT 安装。

- 携带护盾链接且主动效果可用时，为护盾耗尽的存活队友显示友军轮廓。回盾、倒地或技能进入冷却后移除本 Mod 的提示。
- 只为破盾队友将瞄准容错半径从 1 米扩大到 3 米。多人符合时，优先选择本机队伍列表中第一名可见、未倒地的破盾队友。
- 还有护盾的队友保留原版判定。没有合格的破盾目标时，交由游戏选人。过充强度和冷却沿用原版，不会自动施放。

## 游戏内对比

双端沙盒实拍。队友护盾耗尽，距离 12 米，准星向右偏约 9°。白色轮廓提示队友已破盾，能否施放以原版交互提示为准。

| Before · 未启用 | After · 启用后 |
| --- | --- |
| ![未启用时没有充盾提示](docs/before.png) | ![队友出现白色轮廓，准星上方出现充盾提示](docs/after.png) |

## 安装

将发行 ZIP 或其中的单个 Pak 通过支持 InitCave 的 MINT 加载到使用者客户端。无需 Mod Hub、脚本或额外 DLL。其他玩家不会获得本地提示。升级请移除旧版，避免同时加载两个版本。

## 构建

适配 Windows Steam build 27284476。准备 UE 4.27.2、Visual Studio C++、PowerShell 7.4+。在仓库目录执行以下命令。

```powershell
pwsh -File ./scripts/Build-Pak.ps1
```

成品位于 dist。编辑器声明仅供构建，Pak 仅包含 InitCave。

非官方社区项目。游戏及其资产归 Ghost Ship Games 等权利人所有。感谢 DRG Modding 社区、MINT、UAssetAPI 和 repak 的开发者。

MIT 许可仅适用于本项目原创代码。
