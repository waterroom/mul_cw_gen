# 多载波 IQ 复信号生成库

## 简介

这是一个轻量级的 C 库，用于生成多个频率的 IQ 复信号。

- 运行时可配置采样率、采样点数、频率列表和幅度
- 生成 I/Q 复信号样本
- 使用 LUT 查表法计算 sin/cos，无 math.h 运行时依赖

## 当前文件

```
.
├── multi_carrier.h          # IQ 复信号库头文件
├── multi_carrier.c          # IQ 复信号库实现
├── test_multi_carrier_iq.c  # IQ 信号测试程序
├── plot_multi_carrier_iq.py # IQ 信号绘图脚本
└── README.md               # 项目说明
```

## API 说明

### 关键类型

```c
typedef struct {
    float i;
    float q;
} mc_complex_t;

typedef struct {
    float freq_hz;
    float amplitude;
    float phase_rad;    /* 初始相位(弧度) */
} mc_frequency_t;

typedef struct {
    uint32_t sample_rate;
    uint32_t num_samples;
    uint32_t num_frequencies;
    mc_frequency_t *frequencies;
} mc_config_t;
```

### 主要接口

```c
mc_error_t mc_create(mc_generator_t **gen, const mc_config_t *config);
mc_error_t mc_destroy(mc_generator_t *gen);
mc_error_t mc_generate_iq(mc_generator_t *gen, mc_complex_t *output_iq);
mc_error_t mc_update_frequencies(mc_generator_t *gen, const mc_frequency_t *frequencies, uint32_t num_frequencies);
mc_error_t mc_update_sample_rate(mc_generator_t *gen, uint32_t sample_rate);
mc_error_t mc_reset(mc_generator_t *gen);
```

## 编译

```bash
gcc -Wall -O2 -std=c99 -o test_multi_carrier_iq.exe multi_carrier.c test_multi_carrier_iq.c -lm
```

## 运行测试

```bash
.\test_multi_carrier_iq.exe
```

## 绘图

```bash
python plot_multi_carrier_iq.py
```

## 使用示例

```c
#include "multi_carrier.h"
#include <stdlib.h>

int main(void) {
    mc_frequency_t freqs[] = {
        {1000.0f, 0.5f, 0.0f},          /* 1kHz, 幅度0.5, 初始相位0 */
        {2000.0f, 0.3f, M_PI / 4.0f},   /* 2kHz, 幅度0.3, 初始相位45° */
    };

    mc_config_t config = {
        .sample_rate = 8000,
        .num_samples = 8000,
        .num_frequencies = 2,
        .frequencies = freqs,
    };

    mc_generator_t *gen;
    if (mc_create(&gen, &config) != MC_OK) {
        return 1;
    }

    mc_complex_t *output = malloc(sizeof(mc_complex_t) * config.num_samples);
    if (!output) {
        mc_destroy(gen);
        return 1;
    }

    mc_generate_iq(gen, output);

    free(output);
    mc_destroy(gen);
    return 0;
}
```

## 说明

- 该库只保留 IQ 复信号版本
- 适用于嵌入式或信号处理场景
- 仅保留必要源文件和测试脚本