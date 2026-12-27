# Hi3861 OpenHarmony 外设与联网实验

从 LED、按键和 ADC 到 OLED、Wi-Fi 和 MQTT，按单个实验接入 HiSpark Pegasus 的 OpenHarmony LiteOS-M 应用组件。默认运行 ADC 按键控制 LED。两个按键实验共用同一套可在 PC 上测试的判定代码。

![Windows 下真实运行的主机校验窗口](docs/host.png)

## 先验证按键逻辑

安装 Python 3.9+ 和 GCC 后，在项目根目录执行以下命令。运行不需要 SDK、串口和网络，`CC` 可指定另一个 C11 编译器。

```sh
python tests/check.py
```

脚本核对 8 个可选目标及 C 文件路径，然后以严格警告编译并执行 [ADC 测试](tests/test_adc.c)。测试对全部 4096 个恒定 12 位输入逐一比较判键结果，并覆盖长度错误、越界采样、孤立极值、按住和松开。CI 执行同一条命令。

## 实验路径

```mermaid
flowchart LR
    GN[选择一个 GN 目标] --> GPIO[GPIO / PWM]
    GN --> ADC[ADC2 采集 64 点]
    ADC --> F[剔除一个最大值和最小值]
    F --> K[整数判键与按住锁存]
    K --> LED[串口事件或 LED]
    GN --> OLED[I2C0 / SSD1306]
    GN --> STA[Wi-Fi STA]
    STA --> DHCP[MQTT 实验等待 DHCP]
    DHCP --> M[订阅命令与发布状态]
```

| 实验目录 | 目标与观察点 |
| --- | --- |
| [GPIO](demos/01_gpio_led) | `led_demo`、`button_led_demo`，观察周期闪烁或按键输入。 |
| [ADC / PWM](demos/02_adc_multi_key) | `adc_key` 输出按键事件，`adc_key_led` 控制低电平点亮的 GPIO 9，`demo_pwm` 是独立的 PWM 示例。 |
| [OLED](demos/03_ssd1306_oled/ssd1306) | `app` 组合 SSD1306、图形示例和数学库适配。 |
| [Wi-Fi](demos/04_wifi_sta/demo_wifi) | `demo_wifi` 发起 STA 关联请求。请求返回不等于已获得 IP。 |
| [MQTT](demos/05_mqtt_client/mqtt_test) | `mqtt_test` 等待 DHCP，再连接 Broker，订阅命令主题和发布示例消息。 |

[按键解码器](demos/02_adc_multi_key/key_decoder.h) 对剩余 62 点使用固定比例的整数比较。原实验的电压开区间依次为 S1 0.4–0.6 V、S2 0.8–1.1 V、S3 0.01–0.3 V。高于 3.0 V 后清除按住状态。这些分压阈值沿用原板设计，换板需要重新采样确认。

## 集成与演示

1. 准备包含 Hi3861V100 产品配置、LiteOS-M、CMSIS-RTOS2 和 IoT 外设接口的 OpenHarmony 源码树。在独立的应用组件目录中放置 `demos/`，将 [root_BUILD.gn](root_BUILD.gn) 复制为同级 `BUILD.gn`。保留原应用配置备份。
2. 保持 `features` 只有一项生效。若选联网实验，将 [network.example.h](network.example.h) 复制为与 `demos/` 同级的 `network.local.h`，只在本机填写网络参数。MQTT 还需要 SDK 中的 lwIP 与 Paho LiteOS 端口，核对各目标的依赖目录。仅在隔离实验网络使用测试账号，示例使用明文 MQTT。
3. 在 SDK 根目录运行 `hb set` 选择与开发板匹配的产品，再执行 `hb build`。依据对应板卡工具链核对生成文件。默认 ADC 示例使用 GPIO 5 对应的 ADC 输入和 GPIO 9 的 LED，实物接线须与板卡版本相符。
4. 演示可先跑主机测试，再在已验证的硬件上按 S1、S2、S3，观察点亮、关闭、翻转及对应串口事件。按住 S3 应只翻转一次，松开再按才产生下一次事件。网络演示单独换目标进行。

**验证范围** · 主机模拟输入与构建路径已检查。完整 GN 生成、交叉链接、板上 ADC 精度、Wi-Fi 关联和 MQTT 通信仍待 SDK 与开发板验证。

## 翻新候选版

- 修复原组件清单中不存在的目标，默认只启用一个实验，避免重复的启动符号和 GPIO 占用。
- 替换极值中点算法，两个 ADC 示例共用同一解码器。读取失败时不触发按键，控制任务主动让出 CPU，LED 翻转依据已设置的输出状态。
- Wi-Fi 和 MQTT 转为独立的本地配置，未取得 IP 时不启动 MQTT。移除当前分支的旧课件、报告、身份显示内容和原始照片。原有历史仍保留，曾经写入的凭据需另行轮换。

### 许可边界

已有构建文件保留 Huawei Device 的 Apache 2.0 声明，部分 OLED 代码保留 HiHope 的署名和再分发条件。SSD1306、字库、数学库移植及外部 SDK 需分别核对上游许可。仓库没有统一授予开源许可证。

建议 Topics · `hi3861` `openharmony` `embedded-c` `adc` `ssd1306` `iot`

## 提交前检查

把实际连接参数只放在本机的 `network.local.h`。执行 `git add` 后、提交前，在仓库根目录运行以下命令。Windows 可用 `python` 代替 `python3`。

```sh
python3 tests/check_staged.py
python3 tests/test_staged.py
```

第一项读取 Git 暂存区的完整快照，拒绝本机配置、未审核附件、疑似学号或报告文件名及部分硬编码连接参数。修改网络模板或现有演示截图时，先人工核查隐私，再更新脚本中的 SHA-256 摘要。第二项使用合成样例测试检查规则。失败信息只显示类别和可用行号，请在本机检查暂存内容，避免把原文复制到公开日志。

CI 在推送后才运行，无法阻止已经推送的内容公开。这些规则不能覆盖所有写法，也不扫描历史。发现真实凭据曾被提交时，应先停用或轮换，再处理已有副本。

如需在本机自动拦截，可在审阅钩子与检查脚本后，先用 `git config --get core.hooksPath` 核对现有配置并检查已有钩子。未使用其他钩子时，在该仓库内执行 `git config --local core.hooksPath .githooks`。已有项目钩子时可把检查命令集成到现有流程，避免覆盖。用 `git config --local --unset core.hooksPath` 可撤销上述新设置。钩子只能检查当前提交的文件，不能清除旧提交。
