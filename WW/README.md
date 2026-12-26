# Sekiro Weapon Wheel — ModEngine3 原生 DLL 移植

把《只狼：影逝二度》的**武器轮盘 MOD（简体中文版）** 从「伪装 `dinput8.dll` 注入」移植为 **ModEngine3 原生 DLL**。

- 原 MOD 作者：Tmsrise（Nexus Mods #1058）
- 本项目fork自: https://github.com/mrj760/Sekiro-Weapon-Wheel/
- 移植内容：去掉 `dinput8.dll` 代理层，改为 ModEngine3 直接 `LoadLibrary` 加载，并让资源路径改为「DLL 所在目录相对」。
- 游戏要求：Sekiro **v1.06**（Hook 地址按 v1.06 写死）。
- 原mod支持链式启动dinput8.dll，但这类mod和me3完全不兼容而且会出错，所以千万千万不要尝试chainload `dinput8.dll` 改名的dll。
- 后果自负（我的电脑已因此蓝屏过一次）。

---

## 一、目录说明

| 路径 | 说明 |
| --- | --- |
| `C:\Users\MLSeven\Desktop\WW` | 移植后的源码 + 编译产物 + 资源 + 配置 |
| `WW\Sekiro Weapon Wheel.sln` | Visual Studio 解决方案 |
| `WW\Sekiro Weapon Wheel\` | 工程源码（入口为 `dllmain.cpp`） |
| `WW\build\x64\Release\WeaponWheel.dll` | MSBuild 编译产物 |
| `WW\WeaponWheel.dll` | 编译产物副本（可直接使用） |
| `WW\WeaponWheelResources\` | 运行必需资源（字体 / 图标 / 配置） |
| `WW\WeaponWheel.me3` | ModEngine3 配置文件 |
| `C:\Users\MLSeven\Desktop\ME3` | 已编译好的 ModEngine3（0.14.0） |
| `C:\Users\MLSeven\Desktop\me3-0.14.0` | ModEngine3 源码 |

---

## 二、移植改了什么

- 删除 `dinput8_asm.asm`（跳转到真 `dinput8.dll` 的裸汇编）。
- 删除 `dinput8.def`（`DirectInput8Create` 导出定义）。
- `dinput8.cpp` → `dllmain.cpp`：去掉 `mProcs` / `mImportNames` / `InitProxyExports` 等代理逻辑；`DllMain` 在 `DLL_PROCESS_ATTACH` 只启动一个工作线程，由该线程执行原 `ApplicationLoader::init()`。
- 工程目标名 `dinput8` → `WeaponWheel`，移除 MASM / `.def` 构建引用。
- 新增 `respath.h`：资源路径由「游戏当前目录相对」改为「**DLL 所在目录相对**」，所以 `WeaponWheel.dll` 与 `WeaponWheelResources` 放同一目录即可，不用再往游戏目录复制文件。
- Hook、图形（ImGui + kiero + MinHook）、功能逻辑保持原样。

---

## 三、编译方法

环境：Visual Studio 2022（含「使用 C++ 的桌面开发」工作负荷）。

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" `
  "C:\Users\MLSeven\Desktop\WW\Sekiro Weapon Wheel.sln" `
  /t:Rebuild /p:Configuration=Release /p:Platform=x64 /m
```

产物：`WW\build\x64\Release\WeaponWheel.dll`。

---

## 四、安装与使用（ModEngine3）

1. 确认游戏为 Sekiro v1.06，游戏内语言设为**简体中文**。
2. 建议保持 `WW` 目录不动（.me3 里的 path 指向 WeaponWheel.dll，不是指向资源目录）， `WeaponWheel.dll` 与 `WeaponWheelResources` 必须放置在同一目录！！！
3. 在 `C:\Users\MLSeven\Desktop\ME3` 目录启动：

```powershell
.\bin\me3.exe launch -p "C:\Users\MLSeven\Desktop\WW\WeaponWheel.me3"
```

`WeaponWheel.me3` 内容：

```toml
profileVersion = "v1"

[[supports]]
game = "sekiro"

[[natives]]
path = 'C:\Users\MLSeven\Desktop\WW\WeaponWheel.dll'
# 请改成你自己的实际位置
```

---

## 五、操作方式

- 手柄：**十字键下 + 右摇杆** 呼出轮盘并选择。
- 键鼠：**Tab + 鼠标** 呼出轮盘并选择。
- 设置：打开游戏暂停菜单，点「武器轮盘设置 [选择]」（或手柄 Back/Select），可调槽位数量（6–10）、选择武技/忍具、高级设置。

---

## 六、注意事项

- 与其它 `dinput8` 类 MOD 不可共存，和其它 me3 native DLL MOD 可共存。
- 不建议把 `dinput8.dll` 和 me3 一起使用，多半会出问题的。更不要用me3加载dinput8.dll这类mod。
- 这是me3 的 native 加载和 dinput8 代理注入的加载时序/导入表劫持冲突导致的，我也不想这样子↑↑↑。
- 需要同时加载多个 DLL 时，在 `.me3` 里再追加一条 `[[natives]]` 即可。每条 [[natives]] 的 path 建议都写绝对路径
- 诊断日志写入 DLL 同目录的 `WeaponWheelChinese.log`。
- 原版已知限制：改分辨率 / 全屏切换后界面可能错位（重启游戏恢复）；仅保存一套轮盘配置。

---

## 七、版权

原 MOD 设计、代码与资源版权归 Tmsrise 所有；本移植仅改动注入方式与资源路径，不主张对上游代码的原创版权。二次分发前请确认上游授权。

## 八、享受Sekiro的欢乐时光

这个难道还要我解释吗？在轮盘的加持下，恭喜你学会了搓招，你已经从 RPG 进入了高速 ACT 了。搓啊（鲜烈的龙啸）。