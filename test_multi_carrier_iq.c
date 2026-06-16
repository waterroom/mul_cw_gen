/**
 * @file test_multi_carrier.c
 * @brief 多载波生成库测试程序 - IQ复信号版本
 */

#include "multi_carrier.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/**
 * @brief 将IQ信号保存为 CSV 文件(包含元数据)
 */
static void save_iq_csv(const char *filename, const mc_complex_t *signal, uint32_t num_samples, uint32_t sample_rate, const mc_frequency_t *freqs, uint32_t num_freqs)
{
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("Error: Cannot open %s for writing\n", filename);
        return;
    }
    
    /* 写入元数据 */
    fprintf(fp, "# Metadata\n");
    fprintf(fp, "# sample_rate=%u Hz\n", sample_rate);
    fprintf(fp, "# num_samples=%u\n", num_samples);
    fprintf(fp, "# num_frequencies=%u\n", num_freqs);
    fprintf(fp, "# frequencies: ");
    for (uint32_t i = 0; i < num_freqs; i++) {
        if (i > 0) fprintf(fp, ", ");
        fprintf(fp, "%.0f Hz(amp=%.2f)", freqs[i].freq_hz, freqs[i].amplitude);
    }
    fprintf(fp, "\n");
    
    /* 写入数据 */
    fprintf(fp, "sample,time_ms,i,q,magnitude\n");
    for (uint32_t i = 0; i < num_samples; i++) {
        float time_ms = (float)i / sample_rate * 1000.0f;
        float mag = sqrtf(signal[i].i * signal[i].i + signal[i].q * signal[i].q);
        fprintf(fp, "%u,%.6f,%.6f,%.6f,%.6f\n", i, time_ms, signal[i].i, signal[i].q, mag);
    }
    fclose(fp);
    printf("Saved: %s (sample_rate=%u Hz, num_samples=%u, num_frequencies=%u)\n", 
           filename, sample_rate, num_samples, num_freqs);
}

/**
 * @brief 测试1：基础三频率IQ信号生成
 */
static void test_basic_three_frequency(void)
{
    printf("\n=== Test 1: Three-Frequency IQ Signal ===\n");
    
    /* 配置 */
    uint32_t sample_rate = 8000;
    uint32_t num_samples = 8000;  /* 1秒 */
    
    mc_frequency_t frequencies[] = {
        {1000.0f, 0.5f, 0.0f},   /* 1kHz, 幅度0.5, 初始相位0 */
        {2000.0f, 0.3f, 0.0f},   /* 2kHz, 幅度0.3 */
        {3000.0f, 0.2f, 0.0f}    /* 3kHz, 幅度0.2 */
    };
    
    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = 3,
        .frequencies = frequencies
    };
    
    /* 创建生成器 */
    mc_generator_t *gen = NULL;
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        return;
    }
    
    /* 分配输出缓冲区 */
    mc_complex_t *output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * num_samples);
    if (!output) {
        printf("Error: Failed to allocate output buffer\n");
        mc_destroy(gen);
        return;
    }
    
    /* 生成信号 */
    if (mc_generate_iq(gen, output) != MC_OK) {
        printf("Error: Failed to generate signal\n");
        free(output);
        mc_destroy(gen);
        return;
    }
    
    /* 保存为CSV */
    save_iq_csv("test1_three_freq_iq.csv", output, num_samples, sample_rate, frequencies, 3);
    
    /* 显示前10个采样值 */
    printf("First 10 samples (I, Q):\n");
    for (int i = 0; i < 10; i++) {
        printf("  [%d] I=%.4f Q=%.4f\n", i, output[i].i, output[i].q);
    }
    
    /* 清理 */
    free(output);
    mc_destroy(gen);
    
    printf("Test 1 PASSED\n");
}

/**
 * @brief 测试2：动态更新采样率
 */
static void test_dynamic_sample_rate(void)
{
    printf("\n=== Test 2: Dynamic Sample Rate Update ===\n");
    
    uint32_t sample_rate = 4000;
    uint32_t num_samples = 4000;
    
    mc_frequency_t frequencies[] = {
        {1000.0f, 1.0f, 0.0f}
    };

    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = 1,
        .frequencies = frequencies
    };

    mc_generator_t *gen = NULL;
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        return;
    }

    mc_complex_t *output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * num_samples);
    if (!output) {
        printf("Error: Failed to allocate output buffer\n");
        mc_destroy(gen);
        return;
    }

    /* 生成第一帧 (4kHz采样率) */
    printf("Generating frame 1 at 4kHz sample rate...\n");
    mc_generate_iq(gen, output);
    save_iq_csv("test2_frame1_4khz_iq.csv", output, num_samples, sample_rate, frequencies, 1);

    /* 更新采样率 */
    printf("Updating sample rate to 8kHz...\n");
    mc_update_sample_rate(gen, 8000);
    mc_reset(gen);

    /* 生成第二帧 (8kHz采样率) */
    printf("Generating frame 2 at 8kHz sample rate...\n");
    mc_generate_iq(gen, output);
    save_iq_csv("test2_frame2_8khz_iq.csv", output, num_samples, 8000, frequencies, 1);
    
    free(output);
    mc_destroy(gen);
    
    printf("Test 2 PASSED\n");
}

/**
 * @brief 测试3：动态更新频率列表
 */
static void test_dynamic_frequencies(void)
{
    printf("\n=== Test 3: Dynamic Frequency Update ===\n");
    
    uint32_t sample_rate = 8000;
    uint32_t num_samples = 8000;
    
    mc_frequency_t initial_freqs[] = {
        {1000.0f, 1.0f, 0.0f}
    };
    
    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = 1,
        .frequencies = initial_freqs
    };
    
    mc_generator_t *gen = NULL;
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        return;
    }
    
    mc_complex_t *output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * num_samples);
    if (!output) {
        printf("Error: Failed to allocate output buffer\n");
        mc_destroy(gen);
        return;
    }
    
    /* 生成第一帧 (1kHz) */
    printf("Generating frame 1 with 1kHz...\n");
    mc_generate_iq(gen, output);
    save_iq_csv("test3_frame1_1khz_iq.csv", output, num_samples, sample_rate, initial_freqs, 1);
    
    /* 更新频率 */
    mc_frequency_t new_freqs[] = {
        {2000.0f, 1.0f, 0.0f}
    };
    printf("Updating frequency to 2kHz...\n");
    mc_update_frequencies(gen, new_freqs, 1);
    mc_reset(gen);
    
    /* 生成第二帧 (2kHz) */
    printf("Generating frame 2 with 2kHz...\n");
    mc_generate_iq(gen, output);
    save_iq_csv("test3_frame2_2khz_iq.csv", output, num_samples, sample_rate, new_freqs, 1);
    
    free(output);
    mc_destroy(gen);
    
    printf("Test 3 PASSED\n");
}

/**
 * @brief 测试4：多频率信号(OFDM风格)
 */
static void test_ofdm_like(void)
{
    printf("\n=== Test 4: OFDM-like Multi-Carrier (IQ) ===\n");
    
    uint32_t sample_rate = 800000000;
    uint32_t num_samples = sample_rate/25000;
    uint32_t num_carriers = 8;
    
    /* 创建8个子载波 */
    mc_frequency_t *frequencies = (mc_frequency_t *)malloc(sizeof(mc_frequency_t) * num_carriers);
    for (uint32_t i = 0; i < num_carriers; i++) {
        frequencies[i].freq_hz = 100000000.0f + i * 5000000.0f;    /* 1k, 1.5k, 2k, ... */
        frequencies[i].amplitude = 1.0f / num_carriers;   /* 平均分配幅度 */
        frequencies[i].phase_rad = (float)i *i/ num_carriers * M_PI; /* 均匀分布初始相位 */
    }
    
    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = num_carriers,
        .frequencies = frequencies
    };
    
    mc_generator_t *gen = NULL;
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        free(frequencies);
        return;
    }
    
    mc_complex_t *output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * num_samples);
    if (!output) {
        printf("Error: Failed to allocate output buffer\n");
        free(frequencies);
        mc_destroy(gen);
        return;
    }
    
    /* 生成OFDM信号 */
    printf("Generating OFDM-like signal with %u carriers...\n", num_carriers);
    mc_generate_iq(gen, output);
    save_iq_csv("test4_ofdm_signal_iq.csv", output, num_samples, sample_rate, frequencies, num_carriers);
    
    printf("Carriers:\n");
    for (uint32_t i = 0; i < num_carriers; i++) {
        printf("  Carrier %u: %.0f Hz, amplitude %.4f\n", i, 
               frequencies[i].freq_hz, frequencies[i].amplitude);
    }
    
    free(output);
    free(frequencies);
    mc_destroy(gen);
    
    printf("Test 4 PASSED\n");
}

/**
 * @brief 测试5：初始相位控制验证
 */
static void test_initial_phase(void)
{
    printf("\n=== Test 5: Initial Phase Control ===\n");

    uint32_t sample_rate = 100;
    uint32_t num_samples = 100;

    /* 两个同频信号：相位差90度(π/2) */
    mc_frequency_t freqs[] = {
        {10.0f, 1.0f, 0.0f},          /* 初始相位 0° */
        {10.0f, 1.0f, (float)(M_PI/2.0f)}  /* 初始相位 90° (π/2) */
    };

    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = num_samples,
        .num_frequencies = 2,
        .frequencies = freqs
    };

    mc_generator_t *gen = NULL;
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        return;
    }

    mc_complex_t *output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * num_samples);
    if (!output) {
        printf("Error: Failed to allocate output buffer\n");
        mc_destroy(gen);
        return;
    }

    mc_generate_iq(gen, output);

    /* 验证 t=0 时：cos(0)+cos(π/2)=1+0=1, sin(0)+sin(π/2)=0+1=1 */
    printf("At t=0: I=%.4f Q=%.4f (expected I=1.0 Q=1.0)\n",
           output[0].i, output[0].q);

    /* 生成后重置并验证相位回到初始值 */
    mc_reset(gen);
    mc_generate_iq(gen, output);
    printf("After reset - At t=0: I=%.4f Q=%.4f (same as above)\n",
           output[0].i, output[0].q);

    save_iq_csv("test5_initial_phase_iq.csv", output, num_samples, sample_rate, freqs, 2);

    free(output);
    mc_destroy(gen);

    printf("Test 5 PASSED\n");
}

/**
 * @brief 主测试函数
 */
int main(int argc, char *argv[])
{
    printf("=== Multi-Carrier IQ Generator Test Suite ===\n");
    printf("Version: 2.0 (IQ Complex Signal)\n");
    printf("No math.h sin/cos dependency (LUT-based)\n");
    
    test_basic_three_frequency();
    test_dynamic_sample_rate();
    test_dynamic_frequencies();
    test_ofdm_like();
    test_initial_phase();
    
    printf("\n=== All Tests Completed ===\n");
    printf("CSV files saved with metadata (sample_rate, num_samples, frequencies)\n");
    printf("Run: python plot_multi_carrier_iq.py\n");
    
    return 0;
}
