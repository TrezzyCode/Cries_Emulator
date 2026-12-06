# Cries

Windows 模拟器定制项目，基于 BlueStacks **4.220.0.4001 / bgp64**，面向 Standoff 2，采用简约暗黑桌面与统一设置界面。

![Cries](assets/brand/cries-wordmark-c-vector-v1.png)

## 当前版本

**V6 ElectricLogo 加载 / V5 实例管理**，已部署到开发安装。普通 `Cries.exe` 自动启动现有 **Android N-64（32 bit apps）** 主实例并加载视角组件，无需命令或体验窗口。

- 统一主窗口、设置页、全屏工具条及键位编辑入口。
- 加载页在原窗口内播放小幅度雷电 ElectricLogo，空白区域透明，电弧下不叠加普通字体；首帧遮罩避免闪现旧界面。完成后释放临时 WebView2，保留原生静态回退及 Cries“减少动画”选项。模拟器与实例管理器加入平滑圆角边缘。
- 多开管理器以 React + Vite / WebView2 完整替换旧页面，使用已批准的 Liquid Obsidian V5 材质与局部玻璃交互。主游戏窗口和设置仍是现有原生实现，后续逐页迁移。
- 从原多开入口、`Cries.Instances.exe` 或 `Cries.exe --instances` 打开实例管理。支持真实实例列表、资源表单、重命名、复制与受保护的删除流程；创建/复制/删除尚未做真实新实例验收。
- 普通帧率上限 60，高帧模式可设置到 1000；设置上限不代表实际达到该帧率。
- 枪械视角：X/Y ±100、Z ±10、垂直 FOV 35–120°。
- RC11 修复贴纸深度遮罩通道；C1 补充狙击贴纸材质。用户确认测试手枪和同一把未开镜狙击的四张贴纸正常跟随。
- 22 组额外审核材质；宿主 OpenGL 绘制仍需满足身份、相机、深度重置和状态检查，调整后恢复原矩阵。
- RC12 跳过重复渲染诊断的相机计算，保持旧诊断记录一致；微基准结果不代表游戏 FPS 涨幅。
- RC15 对 SO2 配置停用未使用的主机加速度计轮询，保留原始输入、方向更新和初始化；其他实例或未知键位类型回退原逻辑。已确认实机分支生效，尚未测得游戏帧率增益。

以上验证不等于所有武器、皮肤、地图、开镜或动作组合均已覆盖。

## 下载

当前 [Releases](https://github.com/TrezzyCode/Cries_Emulator/releases) 中的 **v0.3.0-rc11-c1 组件包**适用于匹配版本和旧 Cries UI30 基线；它不包含 React V5/V6 更新，不应覆盖新的开发安装。当前源码与可复现构建已同步；完整公开安装包仍在开发。

仓库和更新包不包含 BlueStacks 安装器、原厂引擎、Android 磁盘、Standoff 2 APK/资源、Google 或游戏账号数据。需自行准备匹配的原厂安装；本项目未声明这些第三方文件的再分发权利。

## 开发与更新

- [开发说明](docs/DEVELOPMENT.md)：结构、构建依赖和验证边界。
- [发布与同步](docs/PUBLISHING.md)：安全上传、组件包及后续更新流程。
- [更新记录](docs/RELEASE-NOTES.md)。
- [React 技术与界面方案](docs/REACT-UI.md)、[渲染诊断优化](docs/RENDER-PERFORMANCE.md)。

后续开发变更通过 `scripts/Sync-Cries.ps1` 检查并同步到此仓库。只有经过构建审核的组件包发布到 Releases；模拟器运行不依赖同步脚本。
