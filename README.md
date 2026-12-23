# 泊舟 · Dockside

在 Windows 上集中管理 Codex 和 Antigravity 的账号、额度与终端窗口。泊舟默认在宿主机执行命令，使用 Windows Terminal 打开会话。界面由 C++20 和 Qt 6 Widgets 绘制，山水主图随窗口尺寸重新生成。

**[下载 Windows x64 安装包 · v0.2.0](https://github.com/EmyakeLin/Dockside/releases/download/v0.2.0/Bozhou-Setup-0.2.0-x64.exe)**　[所有版本](https://github.com/EmyakeLin/Dockside/releases)　[SHA-256 校验文件](https://github.com/EmyakeLin/Dockside/releases/download/v0.2.0/Bozhou-Setup-0.2.0-x64.exe.sha256)

**[泊舟对话 · Windows x64](https://github.com/EmyakeLin/Dockside/releases/tag/chat-v0.1.0)**　[前端源码和使用说明](src/BozhouChat/)

想在同一个图形窗口里使用 Codex 和 Antigravity，可以下载对话前端的完整 ZIP。它需要已配置的泊舟 Docker 运行环境和 WSL 中的 `/opt/worktree-lab/instance.py`，仅安装上面的 v0.2.0 管理端无法满足这个条件。

![泊舟工作台，展示账号、分周期额度与窗口列表](docs/workbench.png)

*截图使用演示账号和模拟额度。*

## 安装与首次使用

适用于 Windows 10 22H2 或 Windows 11 x64。下载并运行 `Bozhou-Setup-0.2.0-x64.exe`，选择当前用户可写的本地目录。安装向导提供简体中文和英文，应用界面为简体中文。Qt 与 Microsoft Visual C++ 运行库已随包提供。

默认勾选**自动检测并安装**。泊舟会复用本机可用的工具，按需从官方源下载缺少的版本。

| 组件 | 缺少时安装的版本 | 下载量 |
| --- | --- | ---: |
| [Windows Terminal](https://github.com/microsoft/terminal/releases/tag/v1.25.3521.0) | 1.25.3521.0 x64 | 12 MB |
| [Codex CLI](https://github.com/openai/codex/releases/tag/rust-v0.179.0) | 0.179.0 完整包，包含沙箱辅助程序和 rg | 207 MB |
| [Antigravity CLI](https://antigravity.google/docs/install/?tab=cli) | 1.6.1 x64 | 325 MB |

三个工具都缺少时，首次安装需联网下载约 545 MB，建议预留 1.5 GB 空间。泊舟调用 Windows 自带的 `curl.exe` 和 `tar.exe`，核对文件大小与固定 SHA-256 后安装到自己的 `runtime` 目录。不会修改系统 PATH 或覆盖系统工具。跳过、取消或下载失败后，可打开 **设置 → 运行依赖 → 检测与安装**，选中需要的组件重试。只用一个服务时，安装 Windows Terminal 和该服务的 CLI 即可。

该版本没有代码签名。可在下载目录打开 PowerShell，运行 `Get-FileHash .\Bozhou-Setup-0.2.0-x64.exe -Algorithm SHA256`，与同一版本的校验文件核对。

1. 从开始菜单打开「泊舟 Bozhou」，进入「账号池」选择账号，点击「登录」并按提示在浏览器中完成授权。Codex A 和 Antigravity 沿用本机 CLI 的当前登录，Codex B 和新增的本机 Codex 配置各自使用独立的 `CODEX_HOME`。
2. 按 **Ctrl+N**，选择账号、工作目录和可用的文件权限，点击「在本机打开」。已有项目可以直接使用，无须创建 Git 工作树。
3. 点击账号行查看各周期的剩余额度和重置时间。Antigravity 按模型组展示。服务商缺少某个周期的数据时，界面显示「未提供」。按 **F5** 可手动刷新。
4. 在「窗口管理」中聚焦、最小化、平铺或关闭泊舟启动的终端。退出主程序会保留已打开的会话。

终端使用 Windows Terminal 的字体、配色方案和快捷键。升级后请重新开窗。新会话启用 UTF-8 和 VT 处理，支持 ANSI 基础色、256 色和 RGB 真彩色，并清除从父进程继承的禁色设置。最终显示的颜色取决于程序输出与终端配置。后台额度查询保留独立的管道输出。

新安装首次运行时会在安装目录中创建 `Files` 工作区。原有配置继续使用已保存的路径。更新前请保存工作并关闭泊舟与它启动的终端，再运行安装器。可在 Windows 的「已安装的应用」中卸载。卸载会保留 `Files`、`data` 和 `profiles`，包括其中的独立登录数据。卸载会移除带有匹配安装标记的专用工具目录，请勿在 `runtime` 下存放工作文件。

### 无人值守部署

安装器的 `/VERYSILENT` 模式也支持自动安装依赖。传入 `/TASKS="tools"` 显式启用，或用 `/TASKS=""` 跳过。安装器完成只表示主程序已安装，组件状态请检查 `runtime/setup-status.json`。在安装目录中运行 `.\app\Bozhou.exe --check-tools` 只检测，`.\app\Bozhou.exe --setup-tools-silent` 自动补齐，三项全部就绪时返回 0，否则返回 1。

## 从源码构建

需要 Windows x64、Visual Studio 2022 的 C++ 桌面开发工具、CMake、Ninja，以及 Qt 6.8 的 MSVC 2022 x64 组件（Core、Gui、Widgets 和 Svg）。构建后可在设置中补齐运行依赖。

在 PowerShell 中执行以下命令，将 `QTDIR` 改为本机 Qt 目录。

```powershell
git clone https://github.com/EmyakeLin/Dockside.git
Set-Location Dockside
$env:QTDIR = 'C:\Qt\6.8.3\msvc2022_64'
.\src\build.cmd
.\app\Bozhou.exe
```

构建脚本默认使用 Visual Studio 2022 Community 的 `vcvars64.bat`。其他版本可在 x64 开发者命令行中直接用 CMake 和 Ninja 构建。两个可执行文件 `Bozhou.exe` 和 `BozhouTerm.exe` 需要放在同一目录。

### 终端颜色回归测试

构建时设置 `$env:BOZHOU_CHECKS = 'ON'` 并运行 `.\src\build.cmd`。在项目根目录的独立 PowerShell 测试会话中执行下列命令。测试模拟父进程禁色，用 Windows Terminal 的 SGR 状态回显核对基本色、高亮色、256 色和 24 位 RGB，同时检查 UTF-8 以及标准输出与错误流的 VT 模式。测试程序只在开启检查的构建中生成，不随安装包发布。

```powershell
$env:NO_COLOR = '1'
$env:TERM = 'dumb'
$env:FORCE_COLOR = '0'
$id = [guid]::NewGuid().ToString('N').Substring(0,10)
$log = "$PWD\build\colors-$id.txt"
wt.exe -w new new-tab -d "$PWD" "$PWD\app\BozhouTerm.exe" $id - "$PWD\build\BozhouColorCheck.exe" "$log"
foreach ($i in 1..60) {
    if ((Test-Path $log) -and (Get-Item $log).Length) { break }
    Start-Sleep -Milliseconds 200
}
Get-Content $log
```

### 制作安装器

发布构建使用 Qt 6.8.3、Visual Studio 2022 Community 的 x64 CRT 和 Inno Setup 6.7.3。设置 `QTDIR` 后运行以下命令，按需修改编译器路径。脚本在独立目录中编译，按清单收集文件，生成向导插画、安装包和 SHA-256 文件。首次打包会获取固定版本的简体中文翻译并核对摘要。

```powershell
.\installer\package.ps1 -Compiler 'C:\Program Files (x86)\Inno Setup 6\ISCC.exe'
Get-ChildItem .\build\release
```

## Docker 模式的边界

本机模式可以独立使用。切换到 Docker 后，泊舟可以分配按需或常驻容器，设置内存上限、工作目录、挂载权限及代理通道。切回本机会停止轮询 Docker，已运行的容器会继续工作。

**容器模式依赖预先部署的环境。** [bozhou.sh](src/bozhou.sh) 适配 WSL 的 `Ubuntu-24.04` 和 `/opt/worktree-lab`。它依赖已有的 Docker Engine、Compose 网络、代理网关、工作镜像、登录卷及相关脚本。仓库提供适配器，未包含整套 WSL 环境或私有配置。仅安装 Docker 无法直接启动这一模式。

新建配置默认只挂载工作目录。现有配置保留原权限，启动前请检查挂载范围。容器适配器的挂载路径仍限定在 C、D、E 盘，部分内部操作还依赖 `E:\Agents\Files`。本机模式无需 E 盘。容器的代理设置仅影响容器流量。

## 代码导览

| 模块 | 职责 |
| --- | --- |
| [domain](src/domain.h) | 定义操作、账号与会话状态，解析额度，保存配置 |
| [desk](src/desk.cpp) | 处理输入事件、操作分发、表单草稿与确认 |
| [views](src/views.cpp) 和 [sheets](src/sheets.cpp) | 组合工作台、列表与详情面板 |
| [canvas](src/canvas.cpp) 和 [art](src/art.cpp) | 绘制控件、图标和山水主图 |
| [runtime](src/runtime.cpp) | 管理登录、刷新、容器分配和会话生命周期 |
| [tools](src/tools.cpp) 和 [tool_dialog](src/tool_dialog.cpp) | 查找、下载、校验和安装运行依赖，显示进度与重试入口 |
| [windows](src/windows.cpp) 和 [terminal](src/terminal.cpp) | 启动 Windows Terminal，定位窗口并管理会话进程 |

本地偏好、目录、额度缓存和会话记录保存在 `data/`，独立登录配置位于 `profiles/`。这些目录均已在 Git 中排除。分享问题截图时，请先检查账号信息和工作路径。
