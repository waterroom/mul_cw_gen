/**
 * @file multi_carrier.h
 * @brief 多频率载波生成库 - IQ复信号版本
 * @details 支持运行时设置采样率、采样点数、频率列表
 *          生成 I(同相) + Q(正交) 复信号
 *          无 math.h 依赖(sin/cos使用查表法)
 */

#ifndef MULTI_CARRIER_H
#define MULTI_CARRIER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    MC_OK,
    MC_ERR_NULL_PTR,
    MC_ERR_INVALID_PARAM,
    MC_ERR_NO_MEMORY,
    MC_ERR_STATE,
} mc_error_t;

/**
 * @brief IQ复数类型
 */
typedef struct {
    float i;    /**< I分量(同相) */
    float q;    /**< Q分量(正交) */
} mc_complex_t;

/**
 * @brief IQ复数类型 (归一化 int16)
 */
typedef struct {
    short i;    /**< I分量, 范围 ±32767 */
    short q;    /**< Q分量, 范围 ±32767 */
} mc_complex_i16_t;

/**
 * @brief 单个频率配置
 */
typedef struct {
    float freq_hz;      /**< 频率(Hz) */
    float amplitude;    /**< 幅度(0.0~1.0) */
    float phase_rad;    /**< 初始相位(弧度) */
} mc_frequency_t;

/**
 * @brief 生成器配置
 */
typedef struct {
    uint32_t sample_rate;       /**< 采样率(Hz) */
    uint32_t num_samples;       /**< 单次生成的采样点数 */
    uint32_t num_frequencies;   /**< 频率个数 */
    mc_frequency_t *frequencies; /**< 频率表指针 */
} mc_config_t;

/**
 * @brief 生成器元数据(用于输出文件记录)
 */
typedef struct {
    uint32_t sample_rate;
    uint32_t num_samples;
    uint32_t num_frequencies;
} mc_metadata_t;

/**
 * 生成器不透明句柄
 */
typedef struct mc_generator_s mc_generator_t;

/**
 * @brief 创建多载波生成器
 * @param gen 输出句柄指针
 * @param config 配置参数
 * @return 错误码
 */
mc_error_t mc_create(mc_generator_t **gen, const mc_config_t *config);

/**
 * @brief 销毁生成器
 * @param gen 生成器句柄
 * @return 错误码
 */
mc_error_t mc_destroy(mc_generator_t *gen);

/**
 * @brief 生成一帧IQ复信号
 * @param gen 生成器句柄
 * @param output_iq 输出缓冲区(mc_complex_t数组, 长度应为config中的num_samples)
 * @return 错误码
 */
mc_error_t mc_generate_iq(mc_generator_t *gen, mc_complex_t *output_iq);

/**
 * @brief 获取生成器元数据
 * @param gen 生成器句柄
 * @param meta 输出元数据指针
 * @return 错误码
 */
mc_error_t mc_get_metadata(mc_generator_t *gen, mc_metadata_t *meta);

/**
 * @brief 更新频率列表
 * @param gen 生成器句柄
 * @param frequencies 新的频率表
 * @param num_frequencies 频率个数
 * @return 错误码
 */
mc_error_t mc_update_frequencies(mc_generator_t *gen, const mc_frequency_t *frequencies, uint32_t num_frequencies);

/**
 * @brief 更新采样率
 * @param gen 生成器句柄
 * @param sample_rate 新采样率(Hz)
 * @return 错误码
 */
mc_error_t mc_update_sample_rate(mc_generator_t *gen, uint32_t sample_rate);

/**
 * @brief 重置生成器内部状态(相位清零)
 * @param gen 生成器句柄
 * @return 错误码
 */
mc_error_t mc_reset(mc_generator_t *gen);

/**
 * @brief 通过 IFFT 生成等间隔多载波 IQ 复信号
 * @param freq_domain 频域复数符号数组(长度 fft_size)
 * @param time_domain 时域 IQ 输出数组(长度 fft_size)
 * @param fft_size IFFT 点数
 * @return 错误码
 */
mc_error_t mc_generate_ifft_iq(
    const mc_complex_t *freq_domain,
    mc_complex_t *time_domain,
    uint32_t fft_size);

/**
 * @brief 生成一帧归一化 int16 IQ 复信号 (LUT 法)
 * @param gen 生成器句柄
 * @param output 输出缓冲区(mc_complex_i16_t数组)
 * @return 错误码
 * @note 自动按帧峰值归一化到 ±32767，最大化动态范围
 */
mc_error_t mc_generate_iq_i16(mc_generator_t *gen, mc_complex_i16_t *output);

/**
 * @brief 通过 IFFT 生成归一化 int16 IQ 复信号 (等间隔载波)
 * @param freq_domain 频域复数符号数组
 * @param time_domain 时域 int16 IQ 输出数组
 * @param fft_size IFFT 点数
 * @return 错误码
 * @note 自动按帧峰值归一化到 ±32767
 */
mc_error_t mc_generate_ifft_iq_i16(
    const mc_complex_t *freq_domain,
    mc_complex_i16_t *time_domain,
    uint32_t fft_size);

#ifdef __cplusplus
}
#endif

#endif /* MULTI_CARRIER_H */
