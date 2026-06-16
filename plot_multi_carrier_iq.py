#!/usr/bin/env python3
"""
绘制多载波IQ信号 - 时域、频域和星座图分析
包含完整的元数据显示
"""

import sys
import pathlib
import numpy as np
import matplotlib
# matplotlib.use('Agg')  # 注释掉以启用交互模式
import matplotlib.pyplot as plt

def read_iq_csv(csv_file):
    """读取IQ CSV文件，提取元数据"""
    path = pathlib.Path(csv_file)
    if not path.exists():
        print(f"Error: {csv_file} not found")
        return None, None, None
    
    metadata = {}
    data_start_line = 0
    
    with open(path, 'r') as f:
        for i, line in enumerate(f):
            if line.startswith('#'):
                # 解析元数据
                if '=' in line:
                    key_val = line[2:].strip().split('=')
                    if len(key_val) == 2:
                        key = key_val[0].strip()
                        val = key_val[1].strip().rstrip(',')
                        # 去掉常见单位（例如 ' Hz'）以便数值解析
                        if val.endswith(' Hz'):
                            val = val[:-3].strip()
                        metadata[key] = val
                elif 'frequencies:' in line:
                    metadata['freq_list'] = line.split('frequencies:')[1].strip()
            else:
                    # 如果遇到列头（例如 'sample,time_ms,...'），跳过该行
                    if line.startswith('sample'):
                        data_start_line = i + 1
                    else:
                        data_start_line = i
                    break
    
    # 读取数据
    data = np.loadtxt(path, delimiter=',', skiprows=data_start_line)
    if len(data.shape) == 1:
        data = data.reshape(1, -1)
    
    # 提取列
    i_col = data[:, 2]  # I分量
    q_col = data[:, 3]  # Q分量
    
    # 获取采样率
    if 'sample_rate' in metadata:
        sample_rate = int(metadata['sample_rate'])
    else:
        sample_rate = 8000
    
    return i_col, q_col, sample_rate, metadata

def plot_iq_signal(csv_file):
    """绘制IQ信号（时域、频域和星座图）"""
    i_data, q_data, sample_rate, metadata = read_iq_csv(csv_file)
    
    if i_data is None:
        return False
    
    path = pathlib.Path(csv_file)
    
    # 创建图表
    fig = plt.figure(figsize=(14, 10))
    
    # 标题包含元数据
    title = f'{path.stem}\n'
    if 'sample_rate' in metadata:
        title += f"Sample Rate: {metadata['sample_rate']} Hz, "
    if 'num_samples' in metadata:
        title += f"Num Samples: {metadata['num_samples']}, "
    if 'num_frequencies' in metadata:
        title += f"Num Frequencies: {metadata['num_frequencies']}\n"
    if 'freq_list' in metadata:
        title += f"Frequencies: {metadata['freq_list']}"
    
    fig.suptitle(title, fontsize=11, fontweight='bold')
    
    # 时域 I和Q分量
    ax = plt.subplot(2, 3, 1)
    time_ms = np.arange(len(i_data)) / sample_rate * 1000.0
    ax.plot(time_ms, i_data, 'b-', linewidth=0.8, label='I (In-phase)')
    ax.plot(time_ms, q_data, 'r-', linewidth=0.8, label='Q (Quadrature)')
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Amplitude')
    ax.set_title('Time Domain (I & Q)')
    ax.grid(True, alpha=0.3)
    ax.legend()
    if len(time_ms) > 1:
        ax.set_xlim([0, min(5, time_ms[-1])])  # 显示前5ms
    
    # 复信号频域 (Complex spectrum of I + jQ, 正负频率全频谱)
    ax = plt.subplot(2, 3, 2)
    complex_signal = i_data + 1j * q_data
    fft_c = np.fft.fft(complex_signal)
    freqs = np.fft.fftshift(np.fft.fftfreq(len(complex_signal), 1.0/sample_rate))
    power_c = 20 * np.log10(np.abs(np.fft.fftshift(fft_c)) + 1e-12)
    ax.plot(freqs, power_c, 'k-', linewidth=1)
    ax.set_xlabel('Frequency (Hz)')
    ax.set_ylabel('Power (dB)')
    ax.set_title('Complex Spectrum (I + jQ)\nFull Spectrum (Positive & Negative)')
    ax.grid(True, alpha=0.3)
    ax.set_xlim([-sample_rate/2, sample_rate/2])
    ax.set_ylim([-100, max(power_c) + 10])
    
    # Q分量频域 (仅正频率)
    ax = plt.subplot(2, 3, 3)
    n = len(q_data)
    fft_q = np.fft.fft(q_data)
    power_q = 20 * np.log10(np.abs(fft_q) + 1e-12)
    positive_freqs = np.fft.rfftfreq(n, 1.0/sample_rate)
    positive_power_q = power_q[:len(positive_freqs)]
    ax.plot(positive_freqs, positive_power_q, 'r-', linewidth=1)
    ax.set_xlabel('Frequency (Hz)')
    ax.set_ylabel('Power (dB)')
    ax.set_title('Q-Component Spectrum\n(Positive Frequencies Only)')
    ax.grid(True, alpha=0.3)
    ax.set_xlim([0, min(5000, sample_rate/2)])
    ax.set_ylim([-100, max(positive_power_q) + 10])
    
    # IQ星座图 (constellation)
    ax = plt.subplot(2, 3, 4)
    # 采样显示(避免过于密集)
    step = max(1, len(i_data) // 2000)
    ax.scatter(i_data[::step], q_data[::step], s=1, alpha=0.5, c=np.arange(0, len(i_data), step))
    ax.set_xlabel('I (In-phase)')
    ax.set_ylabel('Q (Quadrature)')
    ax.set_title('IQ Constellation Diagram')
    ax.grid(True, alpha=0.3)
    ax.set_aspect('equal')
    
    # 信号幅度
    ax = plt.subplot(2, 3, 5)
    magnitude = np.sqrt(i_data**2 + q_data**2)
    ax.plot(time_ms, magnitude, 'g-', linewidth=0.8)
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Magnitude')
    ax.set_title('Signal Magnitude')
    ax.grid(True, alpha=0.3)
    if len(time_ms) > 1:
        ax.set_xlim([0, min(5, time_ms[-1])])
    
    # 信号相位
    ax = plt.subplot(2, 3, 6)
    phase = np.arctan2(q_data, i_data) * 180 / np.pi
    ax.plot(time_ms, phase, 'm-', linewidth=0.8)
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Phase (degrees)')
    ax.set_title('Signal Phase')
    ax.grid(True, alpha=0.3)
    if len(time_ms) > 1:
        ax.set_xlim([0, min(5, time_ms[-1])])
    
    # 保存图表
    output_file = path.with_suffix('.png')
    plt.tight_layout()
    plt.savefig(output_file, dpi=100)
    print(f"Saved: {output_file}")
    plt.show()
    plt.close()
    
    return True

def main():
    # 要绘制的文件列表
    csv_files = [
        'test1_three_freq_iq.csv',
        'test2_frame1_4khz_iq.csv',
        'test2_frame2_8khz_iq.csv',
        'test3_frame1_1khz_iq.csv',
        'test3_frame2_2khz_iq.csv',
        'test4_ofdm_signal_iq.csv',
    ]
    
    print("Plotting multi-carrier IQ test signals with metadata...")
    
    for csv_file in csv_files:
        try:
            if plot_iq_signal(csv_file):
                print(f"  OK {csv_file}")
        except Exception as e:
            print(f"  ERROR {csv_file}: {e}")
    
    print("\nDone! Check PNG files for visualization.")

if __name__ == '__main__':
    main()
