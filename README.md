# TopOpt / TODESIGNER：Windows 编译与运行指南

本文档介绍如何在 Windows 上完成以下流程：

1. 安装 Visual Studio、Git 和 CMake；
2. 下载并初始化 vcpkg；
3. 安装项目依赖；
4. 使用 CMake 配置项目；
5. 使用 MSVC 编译项目；
6. 检查运行时 DLL；
7. 双击 `todesigner.exe` 运行程序。

---

## 1. 路径约定

本文不使用任何固定磁盘路径。

统一使用以下占位符：

```text
<VCPKG_ROOT>   vcpkg 的安装目录
<PROJECT_ROOT> TopOpt 项目的根目录
```

其中：

- `<VCPKG_ROOT>` 应当是包含 `vcpkg.exe` 的目录；
- `<PROJECT_ROOT>` 应当是包含 `CMakeLists.txt` 的目录。

打开 PowerShell 后，先根据本机实际情况定义：

```powershell
$VCPKG_ROOT = "<vcpkg 的安装路径>"
$PROJECT_ROOT = "<TopOpt 项目的根目录>"
```

请务必将尖括号中的内容替换为本机实际路径，不要原样复制占位符。

后续 PowerShell 命令均使用：

```powershell
$VCPKG_ROOT
$PROJECT_ROOT
```

---

## 2. 开发环境要求

推荐环境：

- Windows 10 或 Windows 11，64 位；
- Visual Studio 2022；
- Git；
- CMake 3.20 或更高版本；
- PowerShell。

安装 Visual Studio 2022 时，至少勾选：

```text
使用 C++ 的桌面开发
```

建议确认以下组件已经安装：

```text
MSVC v143 - VS 2022 C++ x64/x86 生成工具
Windows 10 SDK 或 Windows 11 SDK
适用于 Windows 的 C++ CMake 工具
```

检查 Git 和 CMake：

```powershell
git --version
cmake --version
```

两条命令都能显示版本号后，再继续后面的步骤。

---

## 3. 下载并初始化 vcpkg

进入准备安装 vcpkg 的父目录：

```powershell
Set-Location "<准备安装 vcpkg 的父目录>"
```

克隆 vcpkg：

```powershell
git clone https://github.com/microsoft/vcpkg.git
```

将变量设置为克隆后的 vcpkg 目录：

```powershell
$VCPKG_ROOT = "<vcpkg 的安装路径>"
```

进入 vcpkg 目录：

```powershell
Set-Location "$VCPKG_ROOT"
```

运行初始化脚本：

```powershell
.\bootstrap-vcpkg.bat
```

初始化完成后，以下文件应当存在：

```text
<VCPKG_ROOT>\vcpkg.exe
```

检查：

```powershell
& "$VCPKG_ROOT\vcpkg.exe" version
```

---

## 4. 配置 VCPKG_ROOT 环境变量

当前 PowerShell 会话中设置：

```powershell
$env:VCPKG_ROOT = "$VCPKG_ROOT"
```

检查：

```powershell
$env:VCPKG_ROOT
```

需要永久保存时执行：

```powershell
setx VCPKG_ROOT "<vcpkg 的安装路径>"
```

注意：

- `setx` 不会修改当前已经打开的 PowerShell；
- 执行后需要重新打开终端；
- 当前终端仍可继续使用 `$env:VCPKG_ROOT = "$VCPKG_ROOT"`。

---

## 5. 安装项目依赖

进入 vcpkg 目录：

```powershell
Set-Location "$VCPKG_ROOT"
```

安装 libigl 的 GLFW 和 ImGui 功能，以及 OpenMesh：

```powershell
& "$VCPKG_ROOT\vcpkg.exe" install `
    "libigl[glfw,imgui]:x64-windows" `
    "openmesh:x64-windows"
```

vcpkg 会自动安装相关传递依赖，例如：

```text
Eigen
GLFW
Dear ImGui
OpenGL 相关依赖
OpenMesh
```

项目中的 OpenMP 由 Visual Studio/MSVC 提供，一般不需要额外安装 vcpkg OpenMP 包。

检查依赖：

```powershell
& "$VCPKG_ROOT\vcpkg.exe" list |
    Select-String "libigl|openmesh|eigen3|imgui|glfw"
```

项目统一使用：

```text
x64-windows
```

不要混用：

```text
x86-windows
x64-mingw-dynamic
x64-mingw-static
```

EXE、静态库、导入库和 DLL 的架构必须一致。

---

## 6. 检查项目目录

`<PROJECT_ROOT>` 表示包含 `CMakeLists.txt` 的项目根目录。

项目结构应类似：

```text
<PROJECT_ROOT>
├── CMakeLists.txt
├── README.md
├── src
│   ├── main.cpp
│   ├── app
│   ├── core
│   ├── geometry
│   ├── platform
│   ├── ui
│   ├── viewer
│   ├── voxelization.h
│   ├── voxelization.cpp
│   ├── write_csv.h
│   └── definitions.h
└── topopt
    ├── todll.dll
    ├── libgcc_s_seh-1.dll
    ├── libstdc++-6.dll
    ├── libgomp-1.dll
    ├── libwinpthread-1.dll
    └── 其他运行时 DLL
```

当前项目的 `CMakeLists.txt` 会递归查找：

```text
<PROJECT_ROOT>\topopt
```

以及其子目录中的全部 `.dll`，并在构建结束后复制到 `todesigner.exe` 所在目录。

因此，项目运行所需 DLL 应当放在 `topopt` 目录内。

---

## 7. 清理旧构建目录

首次构建，或者修改了以下内容后，建议删除旧的 `build`：

- vcpkg 路径；
- CMake 工具链；
- vcpkg triplet；
- Visual Studio 版本；
- CMakeLists；
- 依赖版本；
- 编译架构。

执行：

```powershell
Set-Location "$PROJECT_ROOT"

Remove-Item -Recurse -Force "$PROJECT_ROOT\build" `
    -ErrorAction SilentlyContinue
```

---

## 8. 使用 CMake 配置项目

先设置变量：

```powershell
$VCPKG_ROOT = "<vcpkg 的安装路径>"
$PROJECT_ROOT = "<TopOpt 项目的根目录>"

$env:VCPKG_ROOT = "$VCPKG_ROOT"
```

进入项目目录：

```powershell
Set-Location "$PROJECT_ROOT"
```

执行 CMake 配置：

```powershell
cmake -S "$PROJECT_ROOT" -B "$PROJECT_ROOT\build" `
    -G "Visual Studio 17 2022" `
    -A x64 `
    -T host=x64 `
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_TARGET_TRIPLET=x64-windows `
    -DTOPOPT_MSVC_COMPILE_PROCESSES=1
```

参数说明：

| 参数 | 作用 |
|---|---|
| `-S` | 指定项目源码目录 |
| `-B` | 指定 CMake 构建目录 |
| `Visual Studio 17 2022` | 使用 Visual Studio 2022 |
| `-A x64` | 生成 64 位程序 |
| `-T host=x64` | 使用 64 位宿主编译器 |
| `CMAKE_TOOLCHAIN_FILE` | 启用 vcpkg 的 CMake 集成 |
| `VCPKG_TARGET_TRIPLET` | 使用 `x64-windows` 依赖 |
| `TOPOPT_MSVC_COMPILE_PROCESSES=1` | 限制 MSVC 编译进程数量 |

配置成功后通常会显示：

```text
Configuring done
Generating done
Build files have been written to: <PROJECT_ROOT>/build
```

---

## 9. 编译 Release 版本

执行：

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --parallel 1
```

本项目使用大量 Eigen 和 libigl 模板。为了避免：

```text
fatal error C1060: 编译器的堆空间不足
```

推荐同时保留：

```text
-DTOPOPT_MSVC_COMPILE_PROCESSES=1
--parallel 1
```

降低编译并行度只影响编译速度，不影响最终程序的运行性能。

构建成功后，可执行文件通常位于：

```text
<PROJECT_ROOT>\build\Release\todesigner.exe
```

---

## 10. 检查 DLL 是否复制成功

查看 Release 输出目录：

```powershell
Get-ChildItem "$PROJECT_ROOT\build\Release"
```

至少应当存在：

```text
todesigner.exe
todll.dll
```

查看全部 DLL：

```powershell
Get-ChildItem "$PROJECT_ROOT\build\Release\*.dll"
```

如果 `topopt` 中存在 DLL，但输出目录中没有，可以执行完整重新构建：

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --clean-first `
    --parallel 1
```

检查 `todll.dll`：

```powershell
Test-Path "$PROJECT_ROOT\build\Release\todll.dll"
```

正常情况下应输出：

```text
True
```

---

## 11. 双击 EXE 运行

打开 Windows 文件资源管理器，进入：

```text
<PROJECT_ROOT>\build\Release
```

确认 `todesigner.exe` 和所需 DLL 位于同一个目录，然后双击：

```text
todesigner.exe
```

不要只把 `todesigner.exe` 单独复制到桌面，否则程序可能找不到：

```text
todll.dll
libstdc++-6.dll
libgomp-1.dll
libwinpthread-1.dll
```

需要分发程序时，应复制整个：

```text
<PROJECT_ROOT>\build\Release
```

目录。

---

## 12. 从 PowerShell 运行

程序双击后立即退出时，推荐从 PowerShell 启动，以便查看错误信息：

```powershell
Set-Location "$PROJECT_ROOT\build\Release"

.\todesigner.exe
```

也可以直接执行：

```powershell
& "$PROJECT_ROOT\build\Release\todesigner.exe"
```

---

## 13. 程序基本使用顺序

推荐按以下顺序操作：

1. 点击 `Load` 加载三角网格模型；
2. 检查模型尺寸；
3. 设置 `Nel-XYZ`；
4. 确保三个网格数量均不小于 8，并且是 8 的倍数；
5. 点击 `Construct grid`；
6. 选择支撑区域或支撑点；
7. 点击 `Apply support`；
8. 选择载荷区域或载荷点；
9. 设置载荷方向；
10. 点击 `Apply load`；
11. 根据需要设置非设计域；
12. 设置优化参数；
13. 启动拓扑优化；
14. 保存结果。

部分按钮具有前置条件。没有加载模型或没有构造体素网格时，相关操作无法正常完成。

---

## 14. 编译 Debug 版本

执行：

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Debug `
    --parallel 1
```

输出目录通常为：

```text
<PROJECT_ROOT>\build\Debug
```

Debug 和 Release 是两个独立目录，需要分别确认对应目录中存在运行所需 DLL。

---

## 15. 日常重新编译

如果只修改了 `.cpp` 或 `.h`，通常不需要删除 `build`：

```powershell
Set-Location "$PROJECT_ROOT"

cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --parallel 1
```

新增 `.cpp` 文件或修改了 `CMakeLists.txt` 后，建议重新配置：

```powershell
cmake -S "$PROJECT_ROOT" -B "$PROJECT_ROOT\build" `
    -G "Visual Studio 17 2022" `
    -A x64 `
    -T host=x64 `
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_TARGET_TRIPLET=x64-windows `
    -DTOPOPT_MSVC_COMPILE_PROCESSES=1
```

再执行构建：

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --parallel 1
```

---

## 16. 一次性完整构建命令

下面的命令可直接复制到 PowerShell。开始前只需要修改最上方两个路径变量：

```powershell
$VCPKG_ROOT = "<vcpkg 的安装路径>"
$PROJECT_ROOT = "<TopOpt 项目的根目录>"

$env:VCPKG_ROOT = "$VCPKG_ROOT"

Set-Location "$PROJECT_ROOT"

Remove-Item -Recurse -Force "$PROJECT_ROOT\build" `
    -ErrorAction SilentlyContinue

cmake -S "$PROJECT_ROOT" -B "$PROJECT_ROOT\build" `
    -G "Visual Studio 17 2022" `
    -A x64 `
    -T host=x64 `
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_TARGET_TRIPLET=x64-windows `
    -DTOPOPT_MSVC_COMPILE_PROCESSES=1

if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed."
}

cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --parallel 1

if ($LASTEXITCODE -ne 0) {
    throw "Build failed."
}

$ExecutablePath = "$PROJECT_ROOT\build\Release\todesigner.exe"

Write-Host ""
Write-Host "Build completed:"
Write-Host $ExecutablePath
```

编译成功后运行：

```powershell
& "$PROJECT_ROOT\build\Release\todesigner.exe"
```

---

## 17. 常见错误

### 17.1 找不到 libigl 或 OpenMesh

错误示例：

```text
Could not find a package configuration file provided by "libigl"
```

检查依赖：

```powershell
& "$VCPKG_ROOT\vcpkg.exe" list |
    Select-String "libigl|openmesh"
```

确认 CMake 配置命令中包含：

```text
-DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
-DVCPKG_TARGET_TRIPLET=x64-windows
```

然后删除 `build` 并重新配置。

### 17.2 C1060：编译器的堆空间不足

确保配置时使用：

```text
-DTOPOPT_MSVC_COMPILE_PROCESSES=1
```

构建时使用：

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --parallel 1
```

同时建议：

- 使用 `-T host=x64`；
- 关闭占用大量内存的软件；
- 确保 Windows 页面文件没有被禁用；
- 不要盲目添加很大的 `/Zm` 参数。

### 17.3 找不到 todll.dll

检查源 DLL：

```powershell
Test-Path "$PROJECT_ROOT\topopt\todll.dll"
```

重新构建：

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --clean-first `
    --parallel 1
```

检查输出 DLL：

```powershell
Test-Path "$PROJECT_ROOT\build\Release\todll.dll"
```

应输出：

```text
True
```

### 17.4 双击 EXE 后立即关闭

从 PowerShell 启动：

```powershell
Set-Location "$PROJECT_ROOT\build\Release"

.\todesigner.exe
```

常见原因：

- DLL 缺失；
- DLL 不是 x64 架构；
- `todll.dll` 的间接依赖缺失；
- Visual C++ 运行库缺失；
- 项目使用了错误的构建目录。

### 17.5 修改 CMakeLists 后没有生效

删除旧构建目录：

```powershell
Remove-Item -Recurse -Force "$PROJECT_ROOT\build" `
    -ErrorAction SilentlyContinue
```

然后重新执行 CMake 配置和构建。

---

## 18. 快速命令汇总

### 下载 vcpkg

```powershell
Set-Location "<准备安装 vcpkg 的父目录>"

git clone https://github.com/microsoft/vcpkg.git

$VCPKG_ROOT = "<vcpkg 的安装路径>"

Set-Location "$VCPKG_ROOT"

.\bootstrap-vcpkg.bat
```

### 安装依赖

```powershell
& "$VCPKG_ROOT\vcpkg.exe" install `
    "libigl[glfw,imgui]:x64-windows" `
    "openmesh:x64-windows"
```

### 配置项目

```powershell
$PROJECT_ROOT = "<TopOpt 项目的根目录>"

cmake -S "$PROJECT_ROOT" -B "$PROJECT_ROOT\build" `
    -G "Visual Studio 17 2022" `
    -A x64 `
    -T host=x64 `
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
    -DVCPKG_TARGET_TRIPLET=x64-windows `
    -DTOPOPT_MSVC_COMPILE_PROCESSES=1
```

### 编译项目

```powershell
cmake --build "$PROJECT_ROOT\build" `
    --config Release `
    --parallel 1
```

### 运行项目

```powershell
& "$PROJECT_ROOT\build\Release\todesigner.exe"
```
