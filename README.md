# 多载波 IQ 复信号生成库

## 简介

轻量级 C 库，支持两种方式生成多载波 IQ 复信号：

- **LUT 查表法** — 逐载波累加，无 math.h 运行时依赖，支持任意非均匀频率
- **IFFT 法** — 基于 KissFFT，频域任意频率映射到最近 bin，速度极快

## 当前文件

```
.
├── multi_carrier.h           # IQ 复信号库头文件
├── multi_carrier.c           # IQ 复信号库实现
├── kiss_fft.h                # KissFFT 头文件
├── kiss_fft.c                # KissFFT 实现
├── _kiss_fft_guts.h          # KissFFT 内部头文件
├── kiss_fft_log.h            # KissFFT 日志头文件
├── test_multi_carrier_iq.c   # LUT vs IFFT 对比测试
├── plot_multi_carrier_iq.py  # 对比绘图脚本（float + int16）
└── README.md                 # 项目说明
```

## API 说明

### 关键类型

```c
typedef struct {
    float i;
    float q;
} mc_complex_t;

/* 归一化 int16 输出 */
typedef struct {
    short i;    /* 范围 ±32767 */
    short q;
} mc_complex_i16_t;

typedef struct {
    float freq_hz;
    float amplitude;
    float phase_rad;
} mc_frequency_t;

typedef struct {
    uint32_t sample_rate;
    uint32_t num_samples;
    uint32_t num_frequencies;
    mc_frequency_t *frequencies;
} mc_config_t;
```

### 主要接口

**LUT 方法（任意频率）**
```c
/* float 输出 */
mc_error_t mc_create(mc_generator_t **gen, const mc_config_t *config);
mc_error_t mc_destroy(mc_generator_t *gen);
mc_error_t mc_generate_iq(mc_generator_t *gen, mc_complex_t *output_iq);
  /* output: float I/Q, 范围取决于 amplitude 累加值 */

/* int16 归一化输出（自动 peak→±32767） */
mc_error_t mc_generate_iq_i16(mc_generator_t *gen, mc_complex_i16_t *output);
  /* output: int16 I/Q, 每帧峰值自动归一化到 ±32767 */

mc_error_t mc_update_frequencies(mc_generator_t *gen, const mc_frequency_t *frequencies, uint32_t num_frequencies);
mc_error_t mc_update_sample_rate(mc_generator_t *gen, uint32_t sample_rate);
mc_error_t mc_reset(mc_generator_t *gen);
```

**IFFT 方法**
```c
/* float 输出 */
mc_error_t mc_generate_ifft_iq(
    const mc_complex_t *freq_domain,
    mc_complex_t *time_domain,
    uint32_t fft_size);
  /* 频域幅度预乘 fft_size, 时域除以 fft_size, 输出与 LUT 一致 */

/* int16 归一化输出（自动 peak→±32767） */
mc_error_t mc_generate_ifft_iq_i16(
    const mc_complex_t *freq_domain,
    mc_complex_i16_t *time_domain,
    uint32_t fft_size);
```

- `freq_domain` — 频域复数符号（长度 `fft_size`，空子载波置 0）
- `time_domain` — 时域 IQ 输出（长度 `fft_size`）
- `fft_size` — IFFT 点数（KissFFT 支持混合基 2/3/5，不必为 2 的幂）
- int16 版本自动找帧峰值归一化到 ±32767，最大化动态范围

**依赖文件：** `kiss_fft.h`、`kiss_fft.c`、`_kiss_fft_guts.h`、`kiss_fft_log.h`（KissFFT，BSD-3 协议）

## 编译

```bash
gcc -Wall -O2 -std=c99 -o test_multi_carrier_iq.exe multi_carrier.c kiss_fft.c test_multi_carrier_iq.c -lm
```

## 运行测试

```bash
.\test_multi_carrier_iq.exe
```

对比输出示例：
```
LUT  time: 377.00 ms
IFFT time: 2.00 ms
Speedup: 188.5x
Max difference: 2.02e-04
```

## 绘图

```bash
python plot_multi_carrier_iq.py
```

生成两组图：
- `test5_comparison.png` — float 对比（时域 I/Q、差值、频谱、星座图、幅度）
- `test5_comparison_i16.png` — int16 归一化对比（时域 I/Q、频谱、星座图、幅度、差值）

## 使用示例

### LUT 方式 — float 输出

```c
#include "multi_carrier.h"
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(void) {
    uint32_t num_carriers = 800;
    uint32_t sample_rate = 8000;
    uint32_t num_samples = 8000;

    mc_frequency_t *freqs = malloc(sizeof(mc_frequency_t) * num_carriers);
    for (uint32_t i = 0; i < num_carriers; i++) {
        freqs[i].freq_hz = 1000.0f + i * 100.0f;
        freqs[i].amplitude = 1.0f / num_carriers;
        freqs[i].phase_rad = (float)i * i / num_carriers * (float)M_PI;
    }

    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = num_carriers,
        .frequencies = freqs,
    };

    mc_generator_t *gen;
    mc_create(&gen, &config);

    mc_complex_t *output = malloc(sizeof(mc_complex_t) * num_samples);
    mc_generate_iq(gen, output);           /* float I/Q */

    free(output);
    mc_destroy(gen);
    free(freqs);
    return 0;
}
```

### LUT 方式 — int16 归一化输出

```c
#include "multi_carrier.h"
#include <stdlib.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(void) {
    uint32_t num_carriers = 800;
    uint32_t sample_rate = 8000;
    uint32_t num_samples = 8000;

    mc_frequency_t *freqs = malloc(sizeof(mc_frequency_t) * num_carriers);
    for (uint32_t i = 0; i < num_carriers; i++) {
        freqs[i].freq_hz = 1000.0f + i * 100.0f;
        freqs[i].amplitude = 1.0f / num_carriers;
        freqs[i].phase_rad = (float)i * i / num_carriers * (float)M_PI;
    }

    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = num_carriers,
        .frequencies = freqs,
    };

    mc_generator_t *gen;
    mc_create(&gen, &config);

    mc_complex_i16_t *output = malloc(sizeof(mc_complex_i16_t) * num_samples);
    mc_generate_iq_i16(gen, output);       /* int16 I/Q, ±32767 */

    free(output);
    mc_destroy(gen);
    free(freqs);
    return 0;
}
```

### IFFT 方式 — float 输出

```c
#include "multi_carrier.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(void) {
    uint32_t fft_size = 96000;
    uint32_t num_carriers = 800;
    float bin_spacing = 25000.0f;

    mc_complex_t *freq_domain = malloc(sizeof(mc_complex_t) * fft_size);
    mc_complex_t *time_domain = malloc(sizeof(mc_complex_t) * fft_size);

    memset(freq_domain, 0, sizeof(mc_complex_t) * fft_size);
    uint32_t first_bin = (uint32_t)(10000000.0f / bin_spacing + 0.5f);
    for (uint32_t i = 0; i < num_carriers; i++) {
        uint32_t k = first_bin + i;
        float amp = 1.0f / num_carriers;
        float phase = (float)i * i / num_carriers * (float)M_PI;
        freq_domain[k].i = (float)fft_size * amp * cosf(phase);
        freq_domain[k].q = (float)fft_size * amp * sinf(phase);
    }

    mc_generate_ifft_iq(freq_domain, time_domain, fft_size);  /* float I/Q */

    free(freq_domain);
    free(time_domain);
    return 0;
}
```

### IFFT 方式 — int16 归一化输出

```c
#include "multi_carrier.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main(void) {
    uint32_t fft_size = 96000;
    uint32_t num_carriers = 800;
    float bin_spacing = 25000.0f;

    mc_complex_t *freq_domain = malloc(sizeof(mc_complex_t) * fft_size);
    mc_complex_i16_t *time_domain = malloc(sizeof(mc_complex_i16_t) * fft_size);

    memset(freq_domain, 0, sizeof(mc_complex_t) * fft_size);
    uint32_t first_bin = (uint32_t)(10000000.0f / bin_spacing + 0.5f);
    for (uint32_t i = 0; i < num_carriers; i++) {
        uint32_t k = first_bin + i;
        float amp = 1.0f / num_carriers;
        float phase = (float)i * i / num_carriers * (float)M_PI;
        freq_domain[k].i = (float)fft_size * amp * cosf(phase);
        freq_domain[k].q = (float)fft_size * amp * sinf(phase);
    }

    mc_generate_ifft_iq_i16(freq_domain, time_domain, fft_size);  /* int16 I/Q, ±32767 */

    free(freq_domain);
    free(time_domain);
    return 0;
}
```

## 说明

- LUT 法使用 4096 点正弦查表，无 math.h 运行时依赖
- IFFT 法基于 KissFFT（BSD-3 协议），支持混合基（2/3/5）；频率通过 bin 索引 `freq / (sample_rate / fft_size)` 映射，增大 `fft_size` 可提高频率分辨率
- `mc_generate_ifft_iq` 对频域幅度做了 `fft_size` 倍预乘 + IFFT 后 `1/fft_size` 归一化，使输出与 `mc_generate_iq` 一致
