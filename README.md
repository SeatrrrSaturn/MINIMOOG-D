# MINIMOOG MODEL D — VST3

Seater Saturn · 单音模拟合成器插件，DSP 与界面均以 1970 年 Minimoog Model D 为蓝本。

![MINIMOOG D UI](assets/moog_ui.png)

## 界面（硬件面板复刻）

固定 1920 × 840，整体按实物照片重做：

- 胡桃木机箱 + 顶部 3 颗沉头螺丝；面板为哑光皱纹黑铸铝，白色丝印，底部右侧木框嵌 `moog | minimoog` 黑铭牌（面板本身不印大标题）。
- **旋钮**：黑色滚花裙边 + 光滑拉丝银顶 + 凸起银色指针鳍，刻度分主/次；Range、Waveform、Frequency 为带档位/波形/奇数半音刻度的旋转选择旋钮。
- **开关**：实体翘板（双斜切面、中缝、倒角、接触阴影），橙色用于振荡器/滤波器控制，低饱和灰蓝用于音频路由，黑色用于电源；无青绿长条滑块。
- **插孔**：1/4" PHONES 镀铬内凹插座；红宝石电源灯与 Overload 灯。
- **键盘**：44 键 F1–C5 暖象牙白键 + 锥形黑键，无键帽音名；左侧木箱内两颗暖白棱纹滚轮（PITCH / MOD）。
- 布局从左至右严格按信号流：`CONTROLLERS` → `OSCILLATOR BANK` → `MIXER` → `MODIFIERS` → `OUTPUT` → 右侧窄 `POWER` 条。

### 面板控件对应

- **CONTROLLERS**：TUNE；OSCILLATOR MODULATION 橙翘板（`oscModOn`，控制 Mod Wheel 调制是否生效）；GLIDE；MODULATION MIX（连续混合，`modMix`）。
- **OSCILLATOR BANK**：三行 Range（LO/32'/16'/8'/4'/2'）与 Waveform 旋转选择；OSC-1 固定基频，OSC-2 / OSC-3 带 Frequency（−7…+7 半音）旋钮；OSC. 3 CONTROL 竖橙翘板（KBD / LFO）。
- **MIXER**：OSC-1/2/3 VOLUME 三旋钮；5 颗独立蓝灰翘板（Osc1/2/3 On、Noise On、External Input On）；External Input Volume；Overload 灯；Noise Volume；White/Pink 竖翘板。
- **MODIFIERS**：FILTER MODULATION 橙翘板；KEYBOARD CONTROL 1 / 2 橙翘板；CUTOFF FREQUENCY、FILTER EMPHASIS、AMOUNT OF CONTOUR；滤波器 ADS（Attack/Decay/Sustain）；LOUDNESS CONTOUR ADS（无独立 Release，Release 跟随 Decay）；高频共鸣可自激。
- **OUTPUT**：VOLUME；MAIN OUTPUT 蓝翘板；A-440 瞬动蓝翘板（点击把主调音重置到 A=440）；PHONES 插孔。
- **POWER**：红色电源灯 + 黑色竖翘板（与 MAIN OUTPUT 同步，控制总输出通断）。

### EXT 抽屉（插件专属扩展，默认隐藏）

点击右上角 `EXT` 展开，覆盖键盘区域，10 个控件横排：

Pitch Bend Range（1–12 半音）、Mod Wheel Amount、Mod Target（PITCH/FILTER/BOTH 点击循环）、LFO Rate、LFO Amount、Osc2 Fine、Osc3 Fine、Osc2 Sync、Osc3 Sync、Glide On。

原版面板不存在的参数全部收纳在此，不混入硬件面板。

## 音源架构

- 3 振荡器单音架构，波形 TRI / SAW-TRI（连续非对称三角-锯齿混合）/ SAW / SQR / WIDE / NARROW；OSC-3 可切 KBD 或低频调制源；OSC-2/3 硬同步可选；OSC-3 saw-tri 档为反向锯齿。
- 可选调制源：OSC-3 或 NOISE（白/粉）；triangle LFO；Mod Wheel（CC1 或界面调制轮）按 Mod Wheel Amount 与 Mod Target 调制；EXT 专用 LFO 独立于调制轮位置工作。
- 24 dB/oct 四极晶体管梯形低通滤波器，采用零延迟反馈（ZDF）拓扑与输入差分对 tanh 饱和：Self-oscillation 频率精确锁定 Cutoff、最大 Cutoff/Emphasis 下稳定不失控，10 Hz–20.48 kHz。
- GLIDE 按 Model D 原机比例式（Constant Rate）滑音：音高线性移动，八度滑音时间 12 ms–7.2 s，音程越大滑音越长。
- 2× 内部过采样 + 2× 抽取滤波。
- 可选 External 立体声输入总线：宿主中启用侧链/外部输入后，由 MIXER 的 External Input Volume 与蓝色 On 翘板控制。
- Overload 灯由 MIXER 过载峰值驱动，不再是固定音量阈值。
- **预设**：32 个工厂预设（A/B/C/D 四组 × 8），`<` `>` 或点击顶部 PATCH 条切换；MANUAL / WRITE 支持手动与用户槽保存。
- **演奏**：鼠标或 MIDI 键盘；按键按音量包络亮度、LFO 色相高亮；低音优先；弯音与调制轮带 4 ms 去拉链平滑并回中/保持。
- 参数总数 2132；新增 `oscModOn`、`extInOn`；`modMix` 连续 0–1；`osc2Coarse/osc3Coarse` 范围 ±7 半音。所有参数与预设随工程状态完整保存。

## 构建

```bat
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S D:\work\moog -B D:\work\moog\build
ninja -C D:\work\moog\build MoogPlugin_VST3 MoogShot MoogHostTest MoogMiniHost moog_tests
```

（当前已移除 LTO 链接选项，VST3 链接约数十秒。）

## 安装

1. 双击交付目录里的 `install_to_ProgramFiles.cmd`，在 UAC 弹窗点“是”。
2. 脚本会把旧版备份到 `C:\Program Files\Common Files\MoogPlugin_old_HHMMSS.vst3`，再把新版复制到 `C:\Program Files\Common Files\VST3\MoogPlugin.vst3`，结果写入 `D:\work\tmp\moog_install.log`。
3. 也可以直接解压 `MoogPlugin_VST3_new.zip`，覆盖 `C:\Program Files\Common Files\VST3\MoogPlugin.vst3`。

## 验证工具

- `moog_tests.exe`：调音、比例式 Glide 中间点/落点频率、最大 Cutoff/Emphasis 稳定性、LFO 独立性、共鸣、自激频率（ZDF 锁定 452 Hz）、基准速度、32 预设渲染检查、生成 4 个 demo WAV。
- `MoogHostTest.exe`：用 JUCE VST3 宿主加载新 VST3，检查 32 programs、2132 params、state、2 个新硬件面板参数、32 预设 0 静音。
- `MoogShot.exe`：离屏渲染 `moog_ui.png`、`moog_ui_brass.png`、`moog_ui_keys.png`、`moog_ui_ext.png`。
- `MoogMiniHost.exe`：最小 GUI 宿主，打开插件真实窗口。

## 作者

Seater Saturn