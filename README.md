# Amp-Tyrannotophia

Melancholy Dolphin · v0.1.0-r2 · Windows x64 · VST3 / Standalone

新实例的过采样默认 **Off**。打开已有工程会保留原来的过采样设置。

**[下载 Windows x64 安装包（ZIP）](https://github.com/SadBigDolphin/Amp-Tyrannotophia/releases/download/v0.1.0-r2/Tyrannotophia-0.1.0-r2-Windows-x64.zip)** · [查看 v0.1.0-r2 发布说明](https://github.com/SadBigDolphin/Amp-Tyrannotophia/releases/tag/v0.1.0-r2)

为 Downtempo Deathcore 设计的高增益吉他箱头与 4×12 箱体模拟。接入吉他 DI，用 TIGHT 收紧失真前的低频，用 MASS 调整闷音的重量，再用 GRIND 和 SAG 控制失真颗粒与后级回弹。

![Tyrannotophia 主面板](docs/Tyrannotophia.png)

[调音与预设指南](effect_plugins/Tyrannotophia/README.md) · [箱体面板](docs/Cabinet.png) · [后置均衡](docs/Post-EQ.png) · [38 个宿主参数](effect_plugins/Tyrannotophia/parameters.json)

## 音色与信号链

- 噪声门从干声检测拨弦，在箱体前衰减信号。Hard 适合突然停顿，Natural 保留更长的尾音。
- 内置 Boost、五级失真前级和动态后级。可独立关闭 Boost、箱头、箱体及后置均衡。
- 两种扬声器音色和双麦克风混合。内置响应由算法合成，也可导入 WAV IR，随工程保存。
- 六个工厂预设，过采样可选 Off（默认）、4× 或 8×。三档延迟均为 65 个采样点。

## 从源码构建

使用 Visual Studio 2026 的 x64 C++ 工具链和 CMake。将 [JUCE](https://github.com/juce-framework/JUCE) 源码放在仓库根目录的 `JUCE/` 下。本版本使用 JUCE 9.0.7。若已有 JUCE，可在配置命令中额外指定 `-DJUCE_SOURCE_DIR="D:/path/to/JUCE"`。

在仓库根目录打开 PowerShell，依次运行

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target Tyrannotophia_VST3 Tyrannotophia_Standalone --parallel 1 -- /nr:false
```

构建结果位于 `build/effect_plugins/Tyrannotophia/Tyrannotophia_artefacts/Release/`。可运行 `Standalone/Tyrannotophia.exe`，也可以将整个 `VST3/Tyrannotophia.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3` 后重新扫描。宿主注册名为 `Amp-Tyrannotophia`。

按[测试步骤](effect_plugins/Tyrannotophia/README.md#构建和验证)启用检查，可验证插件扫描和工程恢复，并生成一段 36 秒的六预设对比试听。试听使用合成 Drop F 双轨吉他输入。
