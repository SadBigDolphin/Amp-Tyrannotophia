# Amp-Tyrannotophia

**v0.1.0-r2** · 新实例的过采样默认 **Off**。顶栏新增 Off 档，保留 4× 和 8×。宿主新增 Oversampling Enabled 开关，原有倍率映射不变。加载已有工程会恢复原有设置，切换档位不改变插件延迟。

Melancholy Dolphin · 0.1.0 · Windows x64 · VST3 / Standalone

面向 Downtempo Deathcore 的高增益吉他箱头与 4×12 箱体模拟。内置音色使用原创算法和合成箱体响应，未使用第三方采样。V30 / K100 与 D57、D421、R121 标识音色取向，未对具体硬件做实测复刻。

## 开始演奏

- 将整个 `Tyrannotophia.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3`，保留 Contents 子目录。在 FL Studio 重新扫描插件，将效果器插入吉他 DI 的混音器轨道。VST3 注册名为 `Amp-Tyrannotophia`。若宿主按文件名显示，也可以搜索 `Tyrannotophia`。
- 独立版直接打开 `Tyrannotophia.exe`。先调低音量，使用耳机监听，确认声卡输入、输出路由后再解除输入静音。
- 从 Buried Alive 开始。用 INPUT 把重拨峰值调到约 −12 dBFS，调 THRESHOLD 到刚好能切断停顿时的底噪。用 OUTPUT 匹配旁通响度，POWER 可切换到延迟补偿后的原始输入。
- 顶栏过采样菜单默认 Off。宿主用 Oversampling Enabled 开关过采样，Oversampling 保留 4× 和 8× 的原有映射。
- 拖动旋钮可调节参数，悬停显示数值，双击恢复出厂默认值。面板左下的五个开关可独立控制各模块。右侧三个按钮切换编辑页。预设保留输入、输出、过采样、全局旁通和已载入的 IR 文件，切回内置箱体。

## 调音

**闷音糊成一团时**，先提高 TIGHT，减少进入失真级的低频，再调 MASS 恢复后级的低频冲击。GRIND 改变前级非对称失真和中高频颗粒。SAG 决定大动态下后级压缩及恢复，MASTER 改变后级推动量，调节时可用 OUTPUT 补偿响度。

**停顿不够利落时**，选择 Hard，缩短 HOLD 和 RELEASE。Natural 释放更缓，适合延音。噪声门根据输入检测，在箱体前衰减。已经使用 Black Cat 推动时可以关闭 BOOST。使用外部箱体时关闭 CAB，若希望输出完整箱头频响也关闭 EQ。

**箱体页**的 V30 / K100 从明亮中频过渡到厚重低频。A / B 向右增加第二支麦克风。EDGE 向右移至音盆边缘，DIST 向右增加距离感，均通过频响变化模拟。LOAD WAV 可导入单声道或双声道 WAV，支持 8–192 kHz、最长 500 ms、最大 2 MiB。文件随工程保存。选择 User IR 时用导入的响应代替内置箱体与麦克风，未导入时继续使用内置响应。POST EQ 可对两种来源调节低切和高切。

## 试听

`Tyrannotophia.wav` 用同一段合成 Drop F 双轨演奏比较六个预设，每段 6 秒。原始输入为 `Synthetic DI.wav`。未使用实录吉他，也未对每个预设单独归一化。

| 起点 | 预设 | 方向 |
| --- | --- | --- |
| 0 s | Buried Alive | 默认节奏音色 |
| 6 s | Abyssal Weight | 强调低频冲击 |
| 12 s | Concrete Teeth | 突出中高频颗粒 |
| 18 s | Six Feet Under | 偏暗、松散 |
| 24 s | Dead Stop | 快速切断闷音 |
| 30 s | Funeral Procession | 慢回弹、长延音 |

## 构建和验证

从工作区根目录运行以下命令。参数定义和顺序在 `Source/Parameters.h`，清单见 `parameters.json`。

```powershell
./Enter-DevShell.ps1
$p = "effect_plugins/Tyrannotophia"
$b = "build"
$a = "$b/$p"
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64 -DTYRANNOTOPHIA_TESTS=ON
cmake --build $b --config Release --target Tyrannotophia_VST3 Tyrannotophia_Standalone TyrannoChecks TyrannoHost --parallel 1 -- /nr:false
& "$a/Release/TyrannoChecks.exe" $p
& "$a/TyrannoHost_artefacts/Release/TyrannoHost.exe" "$a/Tyrannotophia_artefacts/Release/VST3/Tyrannotophia.vst3" "$p/parameters.json"
```

TyrannoChecks 在 `build/effect_plugins/Tyrannotophia/Release/checks/` 生成截图和试听，验证清单、旋钮、编辑器重开、旁通、IR 加载与恢复、噪声门及自动化。TyrannoHost 用 JUCE 扫描实际 VST3 并检查参数、状态、声道和采样率。过采样菜单可选 Off（默认）、4× 和 8×，三档均报告 65 个采样点延迟，在 48 kHz 下约 1.35 ms。尚未在 FL Studio 或真实吉他录音链路上验证。
