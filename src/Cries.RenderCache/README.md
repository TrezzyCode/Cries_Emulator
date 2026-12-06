# Cries 原生缓冲绑定缓存（独立实验组件）

状态：**核心已实现、独立验证通过，性能门槛未通过，未接入 HD-Player**。

本组件不能直接作为模拟器提帧补丁投放。`build/native-render-cache/Cries.RenderCache.dll` 是开发实验库，不属于当前运行载荷；没有修改 HD-Player、HD-Opengl-Native 或游戏。

## 行为

- 默认关闭；另有 shadow 与 verified 模式。
- 只考虑全局命令顺序中相邻、同 owner、同上下文与代际、同共享组与代际、同驱动代际的非零 COPY_WRITE 绑定。
- verified 模式在候选命中时调用状态查询回调，确认当前驱动实际绑定。匹配才省略绑定驱动调用；不匹配、未知、失败或发生重入则转发。
- 不读取原版 `context+0xb0`，不删除上传、绘制、贴图或粒子。组件也没有任何修改游戏数据的接口。
- shadow 模式只核对，永远调用原驱动。
- 状态、统计和候选都独立存储；热路径不分配内存、不写日志、不查询 glGetError。

## 接入契约

所有共享上下文的每一条命令必须在同一外部渲染锁下经过 Begin/End，包括与缓冲无关的命令。只有明确为单次缓冲绑定的命令可标记 CB_BIND_COMMAND。辅助路径、未知命令、生命周期事件不得伪装成它。

接入层必须提供真实上下文、上下文代际、共享组与资源代际、驱动代际、可靠 owner，以及已经确认支持绑定查询的 capability。上下文销毁/复用、资源删除/复用、驱动替换、未覆盖路径须失效或保守转发。查询回调必须核实 expected context 与当前 context 一致，不能清空 GL 错误，也不能在未知上下文中探测不受支持的枚举。

本轮没有编写或安装满足全部入口覆盖的 BlueStacks 接入层。独立测试通过不等于这些接入条件在模拟器里已成立。

## 验证

`Build-CriesRenderCache.ps1` 构建 DLL、链接该 DLL 的契约测试与真实 OpenGL 测试。`Test-CriesRenderCache.ps1` 运行测试并保存结果，**不安装 DLL**。

```powershell
& 'D:\Cries.prj\scripts\Build-CriesRenderCache.ps1'
& 'D:\Cries.prj\scripts\Test-CriesRenderCache.ps1'
```

编译器仅为开发依赖。使用 Zig 官方 0.15.2 Windows x64 归档，SHA-256 与官方索引核对；来源及哈希保存于 `.tools/zig/provenance.json`。[Zig 官方下载索引](https://ziglang.org/download/index.json)

测试包括 28 项契约边界和 8 项真实驱动检查：相邻重复、不同目标/编号、未知/切换/复用上下文、共享代际、删除、状态不匹配、查询失败、重入、错误保留、shadow 行为以及缓冲上传/回读。

真实驱动测试仅创建并销毁测试进程自己拥有的隐藏窗口和共享 OpenGL 上下文，不读取或操作游戏进程。当前实际驱动：OpenGL 4.6.0，NVIDIA GeForce RTX 4060。

## 性能门槛

测量对象是独立的绑定调用循环，每轮 200,000 次、7 轮、约 10.5% 相邻重复，取中位数。DLL 版结果：原始调用约 **6.487 ns/次**，verified 路径约 **118.890 ns/次**。这不是游戏 FPS 或每帧时间，也不表示游戏会下降相同倍数。该测量还未计入跟踪其他命令的成本。

此版本的验证与管理开销大于省下的绑定调用，故不接入当前运行版、不启用默认优化。不能通过移除生命周期/状态检查来把本轮失败结果包装成合格方案。

完整结果：`inspect/renderer-feasibility/native-cache-implementation-20261203/`。
