# 04 CMake 构建说明（零基础也能看懂）

> 这份文档专门写给没接触过 CMake 的同学。读完你会明白：CMake 是干什么的、本项目两个 `CMakeLists.txt` 每一行什么意思、为什么会有两个 `main.cpp`、以及 gui 文件夹里没有 `Simulation` 为什么却能 `#include "Simulation.h"`。

---

## 一、CMake 是什么？为什么需要它

一个 C++ 项目往往有几十个 `.cpp` 文件。如果手动编译，你得：列出所有源文件、告诉编译器头文件在哪、要链接哪些库、换个编译器（MSVC / MinGW / GCC）参数还全不一样——非常痛苦。

**CMake 就是一个“构建系统生成器”**：你只写一份 `CMakeLists.txt` 描述“我有哪些文件、要生成什么、依赖什么”，它就自动帮你生成 Visual Studio 工程（或 Makefile / Ninja），再调用编译器把程序构建出来。

- 一份配置，Windows（MSVC / MinGW）、Linux（GCC）、Mac 都能用，这叫**跨平台**。
- 打个比方：

```
CMakeLists.txt  =  菜谱（描述怎么做）
cmake 命令      =  厨师（按菜谱操作）
build/ 目录     =  厨房（所有中间产物都在这，不污染食材）
最终的 .exe     =  做好的菜
```

---

## 二、最重要的心智模型：永远是“两步走”

```
① 配置 configure  →  ② 构建 build
cmake -S . -B build    cmake --build build
读 CMakeLists，        真正调用编译器，
生成 VS 工程等         生成 .exe / .lib
```

- 源码原地不动，**所有生成产物都放进 `build/` 目录**，和源码隔离。
- `build/` 是机器相关的生成物，体积大、不通用，所以 `.gitignore` 已经把它忽略，**不提交到 Git**。

---

## 三、本项目有两个 CMakeLists，分工不同

| 文件 | 职责 |
|---|---|
| 根 `CMakeLists.txt` | 构建核心静态库 + 控制台程序，并决定要不要把 Qt 加进来 |
| `gui/CMakeLists.txt` | 只有开启 Qt 时才会被调用，专门构建 Qt 图形界面程序 |

---

## 四、逐块读懂根 `CMakeLists.txt`

下面是仓库里的真实代码，每一块都配了说明。

### 1. 版本与项目声明

```cmake
cmake_minimum_required(VERSION 3.16)          # 要求 CMake 最低版本 3.16
project(SmartDrive_Sim LANGUAGES CXX)         # 项目名；CXX 表示这是 C++ 项目
```

### 2. 一个开关：要不要构建 Qt 界面

```cmake
option(ENABLE_QT_GUI "Build the Qt6 Widgets graphical interface" OFF)
```

- 默认 `OFF`：只构建核心 + 控制台，**零第三方依赖**，任何机器都能编。
- 命令行加 `-DENABLE_QT_GUI=ON` 才会打开 Qt 部分。

### 3. 统一使用 C++17

```cmake
set(CMAKE_CXX_STANDARD 17)              # 用 C++17 标准
set(CMAKE_CXX_STANDARD_REQUIRED ON)     # 编译器必须支持，不支持就报错，不许偷偷降级
set(CMAKE_CXX_EXTENSIONS OFF)           # 关闭编译器自带的方言扩展，保证跨平台一致
```

### 4. 按编译器设置警告与编码

```cmake
if (MSVC)                                   # 用 Visual Studio 编译器时
    add_compile_options(/W4 /permissive- /utf-8)
else ()                                     # 用 GCC / MinGW / Clang 时
    add_compile_options(-Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif ()
```

- `/W4`、`-Wall -Wextra`：打开更多警告，帮我们提前发现问题。
- `/utf-8`：**关键**，告诉 MSVC 源码是 UTF-8 编码，否则中文注释会被按 GBK 误读，报 `C4819` 警告甚至乱码。

### 5. 核心静态库（重点理解）

```cmake
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_library(smartdrive_core STATIC ${CORE_SOURCES})
target_include_directories(smartdrive_core PUBLIC "${CMAKE_SOURCE_DIR}/include")
```

逐行解释：

- `file(GLOB ...)`：自动把 `src/` 下所有 `.cpp` 收集进变量 `CORE_SOURCES`，不用每加一个文件就手写一遍。
- `list(REMOVE_ITEM ...)`：**把 `src/main.cpp` 排除掉**。原因是核心库不能含 `main()`，否则它要同时服务控制台和 Qt 两个入口，会和它们各自的 `main()` 冲突。
- `add_library(smartdrive_core STATIC ...)`：把这些源码编译成一个**静态库**（Windows 上是 `.lib`，Linux 上是 `.a`）。静态库最终会被“打包”进使用它的 exe。
- `target_include_directories(... PUBLIC .../include)`：声明头文件搜索目录。这里的 **`PUBLIC` 是重点**，下面单独讲。

#### 理解 PUBLIC / PRIVATE / INTERFACE 三个关键字

这三个词用来描述“某个设置（比如头文件路径、依赖库）谁能用”：

| 关键字 | 自己（这个库）能用 | 链接我的人能用 |
|---|---|---|
| `PRIVATE` | 是 | 否 |
| `PUBLIC` | 是 | 是（自动继承） |
| `INTERFACE` | 否 | 是 |

核心库这里用 `PUBLIC` 声明 `include/`，于是**任何链接 `smartdrive_core` 的程序，都会自动获得 `include/` 这个头文件搜索路径**——这正是 gui 能直接 `#include "Simulation.h"` 的根本原因。

### 6. 控制台可执行程序

```cmake
add_executable(SmartDriveSim src/main.cpp)
target_link_libraries(SmartDriveSim PRIVATE smartdrive_core)
set_target_properties(SmartDriveSim PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
```

- `add_executable`：声明要生成一个 exe，名字叫 `SmartDriveSim`，入口是 `src/main.cpp`。
- `target_link_libraries(... smartdrive_core)`：把核心静态库链接进来，程序才能调用里面的算法。
- `VS_DEBUGGER_WORKING_DIRECTORY`：让 Visual Studio 调试时的工作目录是项目根，保证 `data/` 始终输出到项目内。

### 7. 条件开启 Qt

```cmake
if (ENABLE_QT_GUI)
    find_package(Qt6 COMPONENTS Widgets REQUIRED)
    add_subdirectory(gui)
endif ()
```

- `find_package`：在系统里查找 Qt6 的 Widgets 模块；`REQUIRED` 表示找不到就直接报错。
- `add_subdirectory(gui)`：进入 `gui/` 子目录，执行那里的 `CMakeLists.txt`。

---

## 五、读懂 `gui/CMakeLists.txt`

```cmake
set(CMAKE_AUTOMOC ON)       # 自动运行 moc：处理 Q_OBJECT / 信号槽 / 元对象
set(CMAKE_AUTORCC ON)       # 自动处理 Qt 资源文件 (.qrc)
set(CMAKE_AUTOUIC ON)       # 自动处理 .ui 表单文件

set(GUI_SOURCES
    main.cpp
    MainWindow.cpp
    RoadView.cpp
    ControlPanel.cpp
    Theme.cpp)

add_executable(SmartDriveSimQt ${GUI_SOURCES})
target_link_libraries(SmartDriveSimQt PRIVATE smartdrive_core Qt6::Widgets)
set_target_properties(SmartDriveSimQt PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_target_properties(SmartDriveSimQt PROPERTIES WIN32_EXECUTABLE ON)
```

- **AUTOMOC / AUTORCC / AUTOUIC**：Qt 程序需要额外的代码生成工具（最典型的是 moc，用来实现信号槽机制）。打开这三个开关，CMake 会自动帮我们跑，不用手动处理。
- `target_link_libraries(... smartdrive_core Qt6::Widgets)`：Qt 程序**同时**链接自己的核心库和 Qt 的 Widgets 组件。
- `WIN32_EXECUTABLE ON`：Windows 下把它做成纯窗口程序，启动时**不额外弹出黑色控制台窗口**。

---

## 六、两个最容易懵的问题（重点）

### 问题 1：为什么有两个 `main.cpp` 却不冲突？

C++ 规定：**一个可执行程序（exe）有且只能有一个 `main()` 入口**。但我们构建的是**两个不同的 exe**，各自需要一个入口：

```
src/main.cpp   →  SmartDriveSim.exe      （控制台程序）
gui/main.cpp   →  SmartDriveSimQt.exe    （Qt 图形程序）
```

它们属于两个不同的 target，**永远不会被链接到一起**，所以不存在“main 重复定义”。而核心库在第 4 节已经用 `REMOVE_ITEM` 把 `src/main.cpp` 排除了，保证 `main()` 只由这两个入口各自提供。

### 问题 2：gui 里没有 `Simulation`，为什么能 `#include "Simulation.h"`？

这是靠 CMake 在两个阶段分别完成的：

```
① 编译期（找“声明”）
   target_include_directories(smartdrive_core PUBLIC .../include)
   → 链接核心库的 Qt 程序自动继承 include 路径，编译器能找到 Simulation.h

② 链接期（拿“实现”）
   target_link_libraries(SmartDriveSimQt PRIVATE smartdrive_core)
   → 把编译好的 Simulation.cpp 等核心实现，整体打包进 Qt 的 exe
```

关系图：

```
                 smartdrive_core（核心静态库，零 Qt 依赖）
        Road / IDM / MOBIL / Simulation ...（不含 main）
                    ▲                    ▲
        链接核心     │                    │    链接核心
        src/main.cpp │                    │ gui/main.cpp
        （控制台入口）│                    │ （Qt 入口）
        → SmartDriveSim.exe               → SmartDriveSimQt.exe
```

---

## 七、实际命令速查（Windows / PowerShell）

### 控制台版本（默认，零依赖）

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\SmartDriveSim.exe
```

### Qt 图形界面版本（可选）

```powershell
cmake -S . -B build-qt -G "Visual Studio 17 2022" -A x64 `
      -DENABLE_QT_GUI=ON `
      -DCMAKE_PREFIX_PATH="D:\Qt\6.8.3\msvc2022_64"
cmake --build build-qt --config Release
.\build-qt\gui\Release\SmartDriveSimQt.exe
```

### 常用参数含义

| 参数 | 含义 |
|---|---|
| `-S .` | Source，源码目录（`.` 表示当前目录） |
| `-B build` | Build，构建产物输出目录 |
| `-G "Visual Studio 17 2022"` | Generator，指定用哪个生成器/编译器 |
| `-A x64` | 指定 64 位平台 |
| `-D变量=值` | 定义变量，比如开关、Qt 路径 |
| `--config Release` | 多配置生成器（如 VS）选择 Release 或 Debug |
| `CMAKE_PREFIX_PATH` | 告诉 CMake 去哪个路径找 Qt 等依赖 |

---

## 八、常见问题 FAQ

1. **改了 `CMakeLists.txt`，Visual Studio 里没生效？**
   重新执行一次 configure（VS 内置 CMake 会提示“重新生成缓存”），让它重新读取配置。

2. **新增了一个 `.cpp` / `.h`，要手动写进 CMake 吗？**
   不用。本项目用 `file(GLOB ... CONFIGURE_DEPENDS)` 自动收集 `src/` 下的 cpp；但新增文件后最好重新 configure 一次，确保被发现。

3. **报错找不到 `Qt6`？**
   要么没加 `-DENABLE_QT_GUI=ON`，要么 `CMAKE_PREFIX_PATH` 没指向正确的 Qt 套件目录。

4. **`build/` 目录能删吗？**
   能，随时可删，里面全是生成产物。删掉后重新跑两条命令即可恢复，不会影响源码。

5. **为什么 `build/` 不提交 Git？**
   它是体积大、且和具体机器绑定的生成物，没有共享价值，已在 `.gitignore` 中忽略。

6. **遇到中文乱码或 `C4819`？**
   项目已通过 `/utf-8` 处理；请始终用 UTF-8 编码保存源码，不要改成 GBK。

7. **Debug 和 Release 有什么区别？**
   Debug 带调试信息、不做优化，方便断点排查；Release 经过优化、运行更快。交作业和现场演示用 **Release**。

8. **configure 报 `No CMAKE_CXX_COMPILER could be found`，但本机明明装了 VS2022？**
   本机组长的机器上，MSVC 装在含中文的路径 `D:\Visual Studio\项目目录`，CMake 4.x 的 **Visual Studio 生成器**在解析编译标识（CompilerIdCXX 工程）时会失败，于是报“找不到 C++ 编译器”。**与控制台/Qt 目标无关，两个目标都编不出来**。
   绕过办法：不脱离 Visual Studio 开发环境，改用 **Ninja 生成器 + vcvars64**。本机已在 `build/qt_build.bat` 放了一个便利脚本（`build/` 不入库，换机器请直接把下面的命令存成 .bat）：

   ```powershell
   cmd /c "C:\Users\Lenovo\Desktop\SmartDrive-Sim\build\qt_build.bat"
   ```

   脚本内容等价于：

   ```bat
   call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
   cmake -S . -B build-qt -G Ninja -DCMAKE_BUILD_TYPE=Release ^
         -DENABLE_QT_GUI=ON -DCMAKE_PREFIX_PATH=D:\Qt\6.8.3\msvc2022_64
   cmake --build build-qt
   ```

   换成 Ninja 后 CMake 不再解析 VS 工程，编译器识别正常，产物在 `build-qt\SmartDriveSim.exe` 与 `build-qt\gui\SmartDriveSimQt.exe`。

9. **`SmartDriveSimQt.exe` 双击没反应 / 退出码 `0xC0000135`（找不到 DLL）？**   缺运行期 DLL。仅把 `D:\Qt\6.8.3\msvc2022_64\bin` 加进 `PATH` **不够**，Qt6Gui 还依赖 `d3dcompiler_47.dll` 等文件。标准做法是用 windeployqt 把依赖拷到 exe 旁边：

   ```powershell
   D:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe --release --no-translations build-qt\gui\SmartDriveSimQt.exe
   .\build-qt\gui\SmartDriveSimQt.exe
   ```

   部署后 exe 目录会多出 `Qt6*.dll`、`platforms\qwindows.dll`、`styles\`、`D3Dcompiler_47.dll` 等；这些都在 `build-qt/` 下，已被 `.gitignore` 忽略，不提交。

10. **怎么跑 `tests_env/` 里的环境模块测试？**
    走 CMake 的一个可选开关（对应原 `tools/run_env_tests.sh`，脚本已移出仓库）：

    ```powershell
    cmake -S . -B build -DENABLE_ENV_TESTS=ON
    cmake --build build --config Release
    .\build\Release\env_tests_module.exe      # 车道/道路/场景模块单测
    .\build\Release\env_tests_behavior.exe    # 四套场景的行为验证
    ```

    不带 `-DENABLE_ENV_TESTS=ON` 时这两个目标不会生成，默认构建完全不受影响。

---

## 九、术语小词典

| 术语 | 通俗解释 |
|---|---|
| target（目标） | 库或 exe 的统称，是 CMake 管理的基本单元 |
| 静态库 / 动态库 | 静态库（`.lib/.a`）被打包进 exe；动态库（`.dll/.so`）运行时单独加载 |
| 编译 / 链接 | 编译把单个源码变成目标文件；链接把多个目标文件和库拼成最终 exe |
| include 路径 | 编译器搜索头文件的目录列表 |
| 生成器（Generator） | CMake 生成的底层构建类型，如 VS 工程、Ninja、Makefile |
| `CMakeCache.txt` | configure 时生成的缓存，记录本次配置的变量与路径 |

---

> 配合阅读：[01 开发环境搭建](01_开发环境搭建.md)、[02 架构与接口契约](02_架构与接口契约.md)。
