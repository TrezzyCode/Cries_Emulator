# Cries

Windows 模拟器定制项目，基于 BlueStacks **4.220.0.4001 / bgp64**，面向 Standoff 2，采用简约暗黑桌面与统一设置界面。

![Cries](assets/brand/cries-wordmark-c-vector-v1.png)

## 当前版本

**UI 0.3.0 / Viewmodel RC11 + C1**。开发机上已部署。普通 `Cries.exe` 自动启动现有 **Android N-64（32 bit apps）** 实例并加载视角组件，无需命令或体验窗口。

- 统一主窗口、设置页、全屏工具条及键位编辑入口。
- 普通帧率上限 60，高帧模式可设置到 1000；设置上限不代表实际达到该帧率。
- 枪械视角：X/Y ±100、Z ±10、垂直 FOV 35–120°。
- RC11 修复贴纸深度遮罩通道；C1 补充狙击贴纸材质。用户确认测试手枪和同一把未开镜狙击的四张贴纸正常跟随。
- 22 组额外审核材质；宿主 OpenGL 绘制仍需满足身份、相机、深度重置和状态检查，调整后恢复原矩阵。

以上验证不等于所有武器、皮肤、地图、开镜或动作组合均已覆盖。

## 下载

从 [Releases](https://github.com/TrezzyCode/Cries_Emulator/releases) 获取 **Cries 组件更新包**，用于已有匹配版本和 Cries UI30 基线的开发安装。全新电脑的一键安装流程仍在开发。

仓库和更新包不包含 BlueStacks 安装器、原厂引擎、Android 磁盘、Standoff 2 APK/资源、Google 或游戏账号数据。需自行准备匹配的原厂安装；本项目未声明这些第三方文件的再分发权利。

## 开发与更新

- [开发说明](docs/DEVELOPMENT.md)：结构、构建依赖和验证边界。
- [发布与同步](docs/PUBLISHING.md)：安全上传、组件包及后续更新流程。
- [更新记录](docs/RELEASE-NOTES.md)。

后续开发变更通过 `scripts/Sync-Cries.ps1` 检查并同步到此仓库。只有经过构建审核的组件包发布到 Releases；模拟器运行不依赖同步脚本。
