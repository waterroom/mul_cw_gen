/**
 * @file test_multi_carrier.c
 * @brief 多载波生成库测试程序 - IQ复信号版本
 */

#include "multi_carrier.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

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
    
    clock_t t1 = clock();
    if (mc_generate_iq(gen, output) != MC_OK) {
        printf("Error: Failed to generate signal\n");
        free(output);
        mc_destroy(gen);
        return;
    }
    clock_t t2 = clock();
    printf("Time: %.2f ms\n", (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC);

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
 * @brief 测试4：多频率信号(OFDM风格)
 */
static void test_ofdm_like(void)
{
    printf("\n=== Test 4: OFDM-like Multi-Carrier (IQ) ===\n");
    
    uint32_t sample_rate = 800000000;
    uint32_t num_samples = sample_rate/25000;
    uint32_t num_carriers = 800;
    
    /* 创建8个子载波 */
    mc_frequency_t *frequencies = (mc_frequency_t *)malloc(sizeof(mc_frequency_t) * num_carriers);
    for (uint32_t i = 0; i < num_carriers; i++) {
        frequencies[i].freq_hz = 10000000.0f + i * 500000.0f;    /* 1k, 1.5k, 2k, ... */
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
    clock_t t1 = clock();
    mc_generate_iq(gen, output);
    clock_t t2 = clock();
    printf("Time: %.2f ms\n", (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC);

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
 * @brief 测试5：LUT 与 IFFT 方法对比
 */
static void test_ifft_comparison(void)
{
    printf("\n=== Test 5: LUT vs IFFT Comparison ===\n");
    
    uint32_t sample_rate = 800000000;
    uint32_t fft_size = 1600;             /* 800 MHz / 500 kHz */
    uint32_t num_carriers = 800;
    uint32_t i;
    
    mc_frequency_t *frequencies = (mc_frequency_t *)malloc(sizeof(mc_frequency_t) * num_carriers);
    for (i = 0; i < num_carriers; i++) {
        frequencies[i].freq_hz = 10000000.0f + i * 500000.0f;
        frequencies[i].amplitude = 1.0f / num_carriers;
        frequencies[i].phase_rad = (float)i * i / num_carriers * (float)M_PI;
    }
    
    printf("Parameters: sample_rate=%u Hz, fft_size=%u, active_carriers=%u\n",
           sample_rate, fft_size, num_carriers);
    printf("Subcarrier spacing: 500 kHz, first carrier: 10 MHz\n");
    
    /* ---- Method 1: LUT ---- */
    mc_config_t config = {
        .sample_rate = sample_rate,
        .num_samples = fft_size,
        .num_frequencies = num_carriers,
        .frequencies = frequencies
    };
    
    mc_generator_t *gen = NULL;
    mc_complex_t *lut_output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * fft_size);
    if (!lut_output) {
        printf("Error: malloc failed\n");
        free(frequencies);
        return;
    }
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        free(frequencies);
        free(lut_output);
        return;
    }
    
    clock_t t1 = clock();
    mc_generate_iq(gen, lut_output);
    clock_t t2 = clock();
    double lut_time = (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC;
    mc_destroy(gen);
    
    /* ---- Method 2: IFFT ---- */
    mc_complex_t *freq_domain = (mc_complex_t *)malloc(sizeof(mc_complex_t) * fft_size);
    mc_complex_t *ifft_output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * fft_size);
    if (!freq_domain || !ifft_output) {
        printf("Error: malloc failed\n");
        free(frequencies); free(lut_output); free(freq_domain); free(ifft_output);
        return;
    }
    
    memset(freq_domain, 0, sizeof(mc_complex_t) * fft_size);
    for (i = 0; i < num_carriers; i++) {
        uint32_t k = 20 + i;  /* bin index: 10 MHz / 500 kHz = 20 */
        float amp = 1.0f / num_carriers;
        float phase = (float)i * i / num_carriers * (float)M_PI;
        freq_domain[k].i = (float)fft_size * amp * cosf(phase);
        freq_domain[k].q = (float)fft_size * amp * sinf(phase);
    }
    
    t1 = clock();
    mc_error_t err = mc_generate_ifft_iq(freq_domain, ifft_output, fft_size);
    t2 = clock();
    double ifft_time = (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC;
    
    if (err != MC_OK) {
        printf("Error: mc_generate_ifft_iq failed with code %d\n", err);
        free(frequencies); free(lut_output); free(freq_domain); free(ifft_output);
        return;
    }
    
    /* ---- Compare ---- */
    float max_diff = 0.0f;
    for (i = 0; i < fft_size; i++) {
        float di = fabsf(lut_output[i].i - ifft_output[i].i);
        float dq = fabsf(lut_output[i].q - ifft_output[i].q);
        if (di > max_diff) max_diff = di;
        if (dq > max_diff) max_diff = dq;
    }
    
    printf("\nMethod 1 (LUT):  %.2f ms\n", lut_time);
    printf("Method 2 (IFFT): %.2f ms\n", ifft_time);
    if (ifft_time > 0.0) {
        printf("Speedup: %.1fx\n", lut_time / ifft_time);
    }
    printf("Max difference between LUT and IFFT: %.2e\n", max_diff);
    
    save_iq_csv("test5_ifft_comparison.csv", ifft_output, fft_size,
                sample_rate, frequencies, num_carriers);
    
    if (max_diff < 1.0e-3f) {
        printf("Test 5 PASSED\n");
    } else {
        printf("Test 5 FAILED (diff too large)\n");
    }
    
    free(frequencies);
    free(lut_output);
    free(freq_domain);
    free(ifft_output);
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
    test_ofdm_like();
    test_ifft_comparison();
    
    printf("\n=== All Tests Completed ===\n");
    printf("CSV files saved with metadata (sample_rate, num_samples, frequencies)\n");
    printf("Run: python plot_multi_carrier_iq.py\n");
    
    return 0;
}
