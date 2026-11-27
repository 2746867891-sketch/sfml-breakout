# Breakout（打砖块）

一个用 **C++17 + SFML 2.5 / 2.6** 编写的窗口版打砖块游戏（课程设计级别的小项目）。

- 全程 `sf::RenderWindow` / `sf::Event` / `sf::Clock` 实现游戏循环，**固定时间步长**更新，垂直同步 + 帧率上限，不忙等；
- 所有图形都由 `sf::RectangleShape` / `sf::CircleShape` / `sf::ConvexShape` **程序化绘制**，不依赖任何图片、音频素材，克隆下来即可编译运行；
- 代码按模块拆分为 `Game` / `Paddle` / `Ball` / `Brick` / `PowerUp`，容器统一用 `std::vector`，无裸 `new` / `delete`。

![游戏截图](docs/screenshot.png)

---

## 1. 环境要求

| 项目 | 要求 |
| --- | --- |
| 编译器 | 支持 C++17（MSVC 2019+ / GCC 8+ / Clang 7+） |
| 构建工具 | CMake 3.16 及以上 |
| 图形库 | **SFML 2.5 / 2.6**（注意：SFML 3.x 的 API 不兼容，不能用） |

## 2. 安装 SFML

> **重要**：vcpkg 里的 `sfml` 端口现在已经升级到 **3.x**，而 3.x 修改了 `sf::Event`、`sf::Text`、`sf::Font` 等接口，本项目用不了。
> 请安装 **2.6.x**。下面给出两种可行方式。

### Windows · 方案一（推荐，最省事）：官方预编译包

1. 打开 <https://www.sfml-dev.org/download/sfml/2.6.1/>，下载 **Visual C++ 17 (2022) - 64-bit** 压缩包；
2. 解压到**没有空格和中文**的目录，例如 `C:\libs\SFML-2.6.1`（下文统一用 `SFML_ROOT` 指代这个目录，换成你自己的路径即可）；
3. 配置 CMake 时把 `SFML_ROOT` 指过去：`-DSFML_DIR=%SFML_ROOT%\lib\cmake\SFML`。

不需要改环境变量：构建脚本会把 `sfml-graphics.dll` 等运行库自动拷到 exe 旁边。

> 判断路径对不对：该目录下应该能看到 `include\SFML\Graphics.hpp`、`lib\cmake\SFML\SFMLConfig.cmake`、`bin\sfml-graphics-2.dll` 这三样。

### Windows · 方案二：vcpkg（需锁定 2.6.1）

在 **“Developer Command Prompt for VS”** 中，把 vcpkg 装到任意英文目录（下文用 `VCPKG_ROOT` 指代）：

```bat
:: 只需改这一行：vcpkg 想放在哪
set VCPKG_ROOT=C:\tools\vcpkg

git clone https://github.com/microsoft/vcpkg %VCPKG_ROOT%
%VCPKG_ROOT%\bootstrap-vcpkg.bat
```

然后在**项目根目录**新建一个 `vcpkg.json`，把版本钉在 2.6.1：

```json
{
  "name": "breakout",
  "version": "1.0.0",
  "dependencies": [ "sfml" ],
  "overrides": [ { "name": "sfml", "version": "2.6.1" } ]
}
```

```bat
:: 在本项目目录下执行（清单模式会自动安装 2.6.1）
%VCPKG_ROOT%\vcpkg install

:: 配置时传入 vcpkg 工具链
cmake -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
```

如果之前已经用 vcpkg 装过 3.x，先执行 `%VCPKG_ROOT%\vcpkg remove sfml:x64-windows` 再重装，避免 CMake 找到 3.x 的配置。

### Linux（Debian / Ubuntu）

```bash
sudo apt update
sudo apt install -y build-essential cmake libsfml-dev
```

Ubuntu 22.04 自带 2.5.1，Ubuntu 24.04 自带 2.6.x，都满足要求。
Fedora：`sudo dnf install gcc-c++ cmake SFML-devel`；Arch：`sudo pacman -S base-devel cmake sfml`。

## 3. 编译与运行

先把仓库拿到本地，再按你的平台选一组命令：

```bash
git clone https://github.com/2746867891-sketch/sfml-breakout.git
cd sfml-breakout
```

### Windows（Visual Studio 生成器，多配置）

```bat
:: 只需改这一行：指向你解压 SFML 2.6.1 的目录
set SFML_ROOT=C:\libs\SFML-2.6.1

cmake -B build -DSFML_DIR=%SFML_ROOT%\lib\cmake\SFML
cmake --build build --config Release
.\build\Release\breakout.exe
```

如果改用 vcpkg，把第一行换成 `set VCPKG_ROOT=C:\tools\vcpkg`，配置命令换成：

```bat
cmake -B build -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
```

> 如果第一步报 `No CMAKE_CXX_COMPILER could be found`（多见于 Visual Studio 装在含中文的路径下），改用 Ninja 生成器，见文末常见问题。

### Windows（MinGW / MSYS2，单配置）

```bat
set SFML_ROOT=C:\libs\SFML-2.6.1
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DSFML_DIR=%SFML_ROOT%\lib\cmake\SFML
cmake --build build
.\build\breakout.exe
```

### Linux

```bash
cd 项目根目录
cmake -B build
cmake --build build -j
./build/breakout
```

## 4. 操作说明

| 按键 | 功能 |
| --- | --- |
| `A` / `←` | 挡板左移 |
| `D` / `→` | 挡板右移 |
| `空格` | 发射球；过关 / 结束界面继续游戏 |
| `P` | 暂停 / 继续（暂停时按 `空格` 也可继续） |
| `R` | 随时重开一局 |
| `Esc` | 退出 |

### 规则

- 初始 3 条命。球从底部掉落扣 1 条命；多球时只有**全部球都掉光**才扣命。
- 清空当前关卡所有砖块后进入下一关，并奖励 `100 × 关卡数` 分。
- 通过第 3 关进入通关画面；命用完则游戏结束，按 `空格` 或 `R` 重新开始。

## 5. 关卡

关卡数据以二维数组写死在 `src/Game.cpp` 的 `kLevelLayouts` 里，每关 **6 行 × 10 列**，改数字即可改关卡。

| 值 | 含义 | 耐久 | 得分 | 颜色 |
| --- | --- | --- | --- | --- |
| `0` | 空位 | — | — | — |
| `1` | 普通砖 | 1 击 | 10 | 蓝 |
| `2` | 加固砖 | 2 击 | 20 | 橙 |
| `3` | 重装砖 | 3 击 | 30 | 紫 |

| 关卡 | 布局特点 | 砖块数 | 基础球速 |
| --- | --- | --- | --- |
| 第 1 关 | 满排经典阵型，中间夹一排加固砖 | 40 | 340 px/s |
| 第 2 关 | 六层金字塔，塔尖为三击重装砖 | 40 | 362 px/s |
| 第 3 关 | 左右对称堡垒，缺口多、整体更硬 | 40 | 384 px/s |

> 砖块上的白色小方点表示“剩余耐久 − 1”；每掉一层耐久颜色都会变暗，破损程度一眼可辨。

## 6. 道具

砖块被击碎时有 **22%** 概率掉落道具。道具向下飘落，**只有被挡板接住才生效**，漏到场地底部即消失。

| 图标 | 名称 | 效果 |
| --- | --- | --- |
| 绿色方块 + 左右箭头 + 横条 | 加长挡板 | 挡板宽度 110 → 186，持续 12 秒；期间挡板变绿，HUD 显示剩余秒数 |
| 紫色方块 + 三个小球 | 分裂多球 | 场上每颗球再分裂出 2 颗（±30°），总球数上限 12，每颗球独立处理碰撞与出界 |

接到道具时左下角会显示约 2 秒的提示文字。

## 7. 项目结构

```
.
├── CMakeLists.txt          # 构建脚本：C++17 / find_package(SFML 2.5) / DLL 拷贝
├── README.md
├── .gitignore
├── .gitattributes          # 统一换行符，避免 Windows / Linux 整文件 diff
├── docs/
│   └── screenshot.png      # 运行截图（README 顶部引用）
└── src/
    ├── main.cpp            # 程序入口，异常兜底
    ├── Game.h / Game.cpp   # 主控：窗口、状态机、固定步长循环、碰撞、关卡、道具、HUD
    ├── Paddle.h / .cpp     # 挡板：移动、限位、加长尺寸切换
    ├── Ball.h / .cpp       # 球：位置、速度、方向设置、绘制
    ├── Brick.h / .cpp      # 砖块：耐久、得分、破碎标记、绘制
    └── PowerUp.h / .cpp    # 道具：下落、碰撞盒、图标绘制
```

类职责划分：

- **Ball / Paddle / Brick / PowerUp** 只描述“自己是什么、怎么画、怎么动”；
- **Game** 是唯一知道全局规则的地方：输入、状态切换、碰撞响应、计分、道具生效。

碰撞判定集中在 `Game` 一处，反弹规则不会散落到各个类里。

## 8. 实现要点

### 8.1 固定时间步长 + 不忙等

```cpp
while (window.isOpen()) {
    processEvents();

    float frameTime = frameClock.restart().asSeconds();
    if (frameTime > 0.1f) frameTime = 0.1f;   // 卡顿保护：单帧最多累计 0.1s
    accumulator += frameTime;

    while (accumulator >= 1.0f / 120.0f) {   // 固定 120Hz 逻辑步长
        update(1.0f / 120.0f);
        accumulator -= 1.0f / 120.0f;
    }

    render();
}
```

- 逻辑固定 120Hz，渲染由 `setVerticalSyncEnabled(true)` + `setFramerateLimit(60)` 控制，不会忙等占满 CPU；
- 单帧累计时间上限 0.1 秒，避免拖动窗口 / 系统卡顿后一次性追帧造成穿模。

### 8.2 挡板的角度反弹

不用“速度直接取反”，而是按撞击点重新计算方向：

```
offset = clamp((ballX - paddleCenterX) / (paddleWidth / 2), -1, 1)   // -1 最左 … 0 正中 … +1 最右
angle  = offset * 60°                                               // 最大偏转 60°
dir    = (sin(angle), -cos(angle))                                  // 向上为负 y
velocity = dir * speed
```

于是：打左侧向左偏，打右侧向右偏，打正中间（`offset ≈ 0`）几乎垂直弹起。
同时 `|vy| ≥ cos60° × speed`，球不会退化成水平来回飞。

### 8.3 不卡进物体、不抖动

1. **先推出、再改向**：碰撞时先把球心修正到物体表面外 `radius + 0.05px`，再处理速度；
2. **方向用绝对值强制**：`v.x = -abs(v.x)` / `v.y = abs(v.y)`，保证速度一定指向“离开表面”的方向，同一帧内重复检测也不会左右横跳；
3. **多砖只解一块**：一步内压到多块砖时，只处理穿透最浅的那块（`min(overlapX, overlapY)` 较小的方向即撞击面），其余交给下一步，避免一整排砖同时判定造成诡异弹道；
4. **子步进**：按 `位移 / (0.8 × 半径)` 把一帧拆成若干小步移动，单步位移不超过球半径，从根上避免高速穿透挡板和砖块；
5. **挡板只接下落中的球**：`velocity.y > 0` 才判定，且球心低于挡板 60% 高度时判为漏球，防止球在挡板内部反复触发。

### 8.4 对象生命周期

- `balls_` / `powerUps_` / `bricks_` 都是 `std::vector` 值语义容器，**没有裸 new/delete**，无内存泄漏风险；
- 出界的球、被接住或掉出屏幕的道具、被击碎的砖块，都在同一帧末尾用 `std::remove_if` + `erase` 一次性清理（erase–remove 惯用法）；
- 被击碎的砖块先标记 `alive = false`（立即失去碰撞体积），帧末再真正移除，避免遍历时迭代器失效。

### 8.5 零素材

球、挡板、砖块、道具、生命图标、底部危险带全部由基础图元绘制。
HUD 文字使用系统字体（Windows `msyh.ttc` / `arial.ttf`，Linux `DejaVuSans.ttf`，macOS `PingFang.ttc`）。
若三者都不存在，游戏会自动降级为“无文字模式”，玩法完全不受影响，也不会因缺字体崩溃。

## 9. 常见问题

**Q：`find_package(SFML 2.5 ...)` 报 “Could not find a configuration file”？**
A：三种可能：① 没装 SFML；② 装的是 SFML 3.x（版本不匹配）；③ 路径没指对。用 `-DSFML_DIR=<你的SFML目录>/lib/cmake/SFML` 显式指定（等价写法：`-DCMAKE_PREFIX_PATH=<你的SFML目录>`），并确认 `SFMLConfig.cmake` 确实在 `lib/cmake/SFML` 下。

**Q：配置时报 `No CMAKE_CXX_COMPILER could be found` 或 `The CXX compiler identification is unknown`？**
A：多半是 Visual Studio 装在**含中文或空格**的目录（例如 `C:\软件\Visual Studio`），VS 生成器写进工程文件的编译器路径会因编码问题失效。两个办法：

```bat
:: 办法一（推荐）：用 Ninja 生成器，在 “x64 Native Tools Command Prompt for VS” 里执行
set SFML_ROOT=C:\libs\SFML-2.6.1
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSFML_DIR=%SFML_ROOT%\lib\cmake\SFML
cmake --build build
.\build\breakout.exe
```

办法二：把 Visual Studio 重装到纯英文路径（如 `C:\VS`）。

**Q：编译通过，运行时提示缺少 `sfml-graphics-2.dll`？**
A：本项目会在 POST_BUILD 阶段自动拷贝 DLL；若使用静态库或自定义路径，把 SFML 的 `bin` 目录加入 `PATH` 即可。

**Q：界面没有文字？**
A：系统缺少候选字体，程序已自动降级。安装任意常见字体（Linux：`sudo apt install fonts-dejavu`）即可恢复。

**Q：想改难度？**
A：改 `src/Game.h` 顶部的 `cfg` 常量：`kBallSpeed`（球速）、`kPaddleBoostWidth`（加长道具后的宽度）、`kPowerUpChance`（掉落率）、`kStartLives`（初始命数）；挡板基础宽度 / 移动速度在 `src/Paddle.cpp` 顶部；关卡布局改 `src/Game.cpp` 里的 `kLevelLayouts`。
