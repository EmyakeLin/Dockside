# 泊舟 · Bozhou

在 Windows 上集中管理 Codex 和 Antigravity 的账号、额度与终端窗口。泊舟默认在宿主机执行命令，使用 Windows Terminal 打开会话。界面由 C++20 和 Qt 6 Widgets 绘制，山水主图随窗口尺寸重新生成。

![泊舟工作台，展示账号、分周期额度与窗口列表](docs/workbench.png)

*截图使用演示账号和模拟额度。*

## 从一次会话开始

1. 启动 `app\Bozhou.exe`，在「账号池」确认登录状态。Codex A 和 Antigravity 沿用本机 CLI 的当前登录，Codex B 和新增的本机 Codex 配置各自使用独立的 `CODEX_HOME`。
2. 按 **Ctrl+N**，选择账号、工作目录和可用的文件权限，点击「在本机打开」。已有项目可以直接使用，无须创建 Git 工作树。
3. 点击账号行查看各周期的剩余额度和重置时间。Antigravity 按模型组展示。服务商缺少某个周期的数据时，界面显示「未提供」。按 **F5** 可手动刷新。
4. 在「窗口管理」中聚焦、最小化、平铺或关闭泊舟启动的终端。退出主程序会保留已打开的会话。

## 从源码构建

需要 Windows x64、Visual Studio 2022 的 C++ 桌面开发工具、CMake、Ninja，以及 Qt 6.8 的 MSVC 2022 x64 组件（Core、Gui、Widgets 和 Svg）。运行会话还需 Windows Terminal 及对应的 `codex.exe` 或 `agy.exe`。

在 PowerShell 中执行以下命令，将 `QTDIR` 改为本机 Qt 目录。

```powershell
git clone https://github.com/EmyakeLin/Bozhou.git
Set-Location Bozhou
$env:QTDIR = 'C:\Qt\6.8.3\msvc2022_64'
.\src\build.cmd
.\app\Bozhou.exe
```

构建脚本默认使用 Visual Studio 2022 Community 的 `vcvars64.bat`。其他版本可在 x64 开发者命令行中直接用 CMake 和 Ninja 构建。两个可执行文件 `Bozhou.exe` 和 `BozhouTerm.exe` 需要放在同一目录。

当前版本默认使用 `E:\Agents\Files` 作为工作目录和本机额度查询的起始目录。首次运行前请确保该目录存在。没有 E 盘时，可在 [domain.h](src/domain.h) 和 [windows.cpp](src/windows.cpp) 中调整默认路径再编译。目录选择支持 C、D、E 盘。

## Docker 模式的边界

本机模式可以独立使用。切换到 Docker 后，泊舟可以分配按需或常驻容器，设置内存上限、工作目录、挂载权限及代理通道。切回本机会停止轮询 Docker，已运行的容器会继续工作。

**容器模式依赖预先部署的环境。** [bozhou.sh](src/bozhou.sh) 适配 WSL 的 `Ubuntu-24.04` 和 `/opt/worktree-lab`。它依赖已有的 Docker Engine、Compose 网络、代理网关、工作镜像、登录卷及相关脚本。仓库提供适配器，未包含整套 WSL 环境或私有配置。仅安装 Docker 无法直接启动这一模式。

内置容器配置沿用三盘读写选项。启动会话前请检查挂载权限，建议只挂载任务需要的目录。容器的代理设置仅影响容器流量。

## 代码导览

| 模块 | 职责 |
| --- | --- |
| [domain](src/domain.h) | 定义操作、账号与会话状态，解析额度，保存配置 |
| [desk](src/desk.cpp) | 处理输入事件、操作分发、表单草稿与确认 |
| [views](src/views.cpp) 和 [sheets](src/sheets.cpp) | 组合工作台、列表与详情面板 |
| [canvas](src/canvas.cpp) 和 [art](src/art.cpp) | 绘制控件、图标和山水主图 |
| [runtime](src/runtime.cpp) | 管理登录、刷新、容器分配和会话生命周期 |
| [windows](src/windows.cpp) 和 [terminal](src/terminal.cpp) | 启动 Windows Terminal，定位窗口并管理会话进程 |

本地偏好、目录、额度缓存和会话记录保存在 `data/`，独立登录配置位于 `profiles/`。这些目录均已在 Git 中排除。分享问题截图时，请先检查账号信息和工作路径。
