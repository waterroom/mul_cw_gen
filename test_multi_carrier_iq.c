/**
 * @file test_multi_carrier.c
 * @brief 多载波生成库测试程序 - LUT vs IFFT 对比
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

static void save_iq_csv(const char *filename, const mc_complex_t *signal, uint32_t num_samples, uint32_t sample_rate, const mc_frequency_t *freqs, uint32_t num_freqs)
{
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("Error: Cannot open %s for writing\n", filename);
        return;
    }
    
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

static void save_iq_i16_csv(const char *filename, const mc_complex_i16_t *signal, uint32_t num_samples, uint32_t sample_rate, const mc_frequency_t *freqs, uint32_t num_freqs)
{
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("Error: Cannot open %s for writing\n", filename);
        return;
    }
    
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
    fprintf(fp, "# format: int16 normalized\n");
    
    fprintf(fp, "sample,time_ms,i,q\n");
    for (uint32_t i = 0; i < num_samples; i++) {
        float time_ms = (float)i / sample_rate * 1000.0f;
        fprintf(fp, "%u,%.6f,%d,%d\n", i, time_ms, (int)signal[i].i, (int)signal[i].q);
    }
    fclose(fp);
    printf("Saved: %s (sample_rate=%u Hz, num_samples=%u, num_frequencies=%u, format=int16)\n", 
           filename, sample_rate, num_samples, num_freqs);
}

int main(int argc, char *argv[])
{
    printf("=== LUT vs IFFT Comparison ===\n");
    
    uint32_t sample_rate = 2400u*1000000u;
    uint32_t fft_size = sample_rate / 25000;
    uint32_t num_carriers = 800;
    uint32_t i;
    clock_t t1, t2;
    
    mc_frequency_t *frequencies = (mc_frequency_t *)malloc(sizeof(mc_frequency_t) * num_carriers);
    for (i = 0; i < num_carriers; i++) {
        frequencies[i].freq_hz = 10000000.0f + i * 25000.0f;
        frequencies[i].amplitude = 1.0f / num_carriers;
        frequencies[i].phase_rad = (float)i * i / num_carriers * (float)M_PI;
    }
    
    float bin_spacing = (float)sample_rate / (float)fft_size;
    printf("sample_rate=%u Hz  fft_size=%u  active_carriers=%u\n",
           sample_rate, fft_size, num_carriers);
    printf("bin_spacing=%.0f Hz  first_carrier=%.0f Hz\n",
           bin_spacing, frequencies[0].freq_hz);
    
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
        return 1;
    }
    if (mc_create(&gen, &config) != MC_OK) {
        printf("Error: Failed to create generator\n");
        free(frequencies);
        free(lut_output);
        return 1;
    }
    
    t1 = clock();
    mc_generate_iq(gen, lut_output);
    t2 = clock();
    double lut_time = (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC;
    
    /* LUT int16 */
    mc_complex_i16_t *lut_i16 = (mc_complex_i16_t *)malloc(sizeof(mc_complex_i16_t) * fft_size);
    if (!lut_i16) { printf("Error: malloc failed\n"); free(frequencies); free(lut_output); mc_destroy(gen); return 1; }
    t1 = clock();
    mc_generate_iq_i16(gen, lut_i16);
    t2 = clock();
    double lut_i16_time = (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC;
    
    mc_destroy(gen);
    
    /* ---- Method 2: IFFT ---- */
    mc_complex_t *freq_domain = (mc_complex_t *)malloc(sizeof(mc_complex_t) * fft_size);
    mc_complex_t *ifft_output = (mc_complex_t *)malloc(sizeof(mc_complex_t) * fft_size);
    if (!freq_domain || !ifft_output) {
        printf("Error: malloc failed\n");
        free(frequencies); free(lut_output); free(lut_i16); free(freq_domain); free(ifft_output);
        return 1;
    }
    
    uint32_t first_bin = (uint32_t)(frequencies[0].freq_hz / bin_spacing + 0.5f);
    memset(freq_domain, 0, sizeof(mc_complex_t) * fft_size);
    for (i = 0; i < num_carriers; i++) {
        uint32_t k = first_bin + i;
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
        free(frequencies); free(lut_output); free(lut_i16); free(freq_domain); free(ifft_output);
        return 1;
    }
    
    /* ---- Generate IFFT int16 ---- */
    mc_complex_i16_t *ifft_i16 = (mc_complex_i16_t *)malloc(sizeof(mc_complex_i16_t) * fft_size);
    if (!ifft_i16) {
        printf("Error: malloc failed\n");
        free(frequencies); free(lut_output); free(lut_i16); free(freq_domain); free(ifft_output);
        return 1;
    }
    t1 = clock();
    mc_generate_ifft_iq_i16(freq_domain, ifft_i16, fft_size);
    t2 = clock();
    double ifft_i16_time = (double)(t2 - t1) * 1000.0 / CLOCKS_PER_SEC;
    
    /* ---- Compare ---- */
    float max_diff = 0.0f;
    for (i = 0; i < fft_size; i++) {
        float di = fabsf(lut_output[i].i - ifft_output[i].i);
        float dq = fabsf(lut_output[i].q - ifft_output[i].q);
        if (di > max_diff) max_diff = di;
        if (dq > max_diff) max_diff = dq;
    }
    
    printf("\nLUT  float: %.2f ms  int16: %.2f ms\n", lut_time, lut_i16_time);
    printf("IFFT float: %.2f ms  int16: %.2f ms\n", ifft_time, ifft_i16_time);
    if (ifft_time > 0.0) {
        printf("Speedup: %.1fx\n", lut_time / ifft_time);
    }
    printf("Max difference: %.2e\n", max_diff);
    
    /* Save CSVs */
    save_iq_csv("test5_lut_iq.csv", lut_output, fft_size,
                sample_rate, frequencies, num_carriers);
    save_iq_csv("test5_ifft_iq.csv", ifft_output, fft_size,
                sample_rate, frequencies, num_carriers);
    save_iq_i16_csv("test5_lut_iq_i16.csv", lut_i16, fft_size,
                    sample_rate, frequencies, num_carriers);
    save_iq_i16_csv("test5_ifft_iq_i16.csv", ifft_i16, fft_size,
                    sample_rate, frequencies, num_carriers);
    
    if (max_diff < 1.0e-3f) {
        printf("PASSED\n");
    } else {
        printf("FAILED (diff too large)\n");
    }
    
    free(frequencies);
    free(lut_output);
    free(lut_i16);
    free(freq_domain);
    free(ifft_output);
    free(ifft_i16);
    
    printf("\nRun: python plot_multi_carrier_iq.py\n");
    return 0;
}
