#!/usr/bin/env python3
import sys
import pathlib
import numpy as np
import matplotlib
import matplotlib.pyplot as plt

def read_iq_csv(csv_file):
    path = pathlib.Path(csv_file)
    if not path.exists():
        print(f"Error: {csv_file} not found")
        return None, None, None, None
    
    metadata = {}
    data_start_line = 0
    
    with open(path, 'r') as f:
        for i, line in enumerate(f):
            if line.startswith('#'):
                if '=' in line:
                    key_val = line[2:].strip().split('=')
                    if len(key_val) == 2:
                        key = key_val[0].strip()
                        val = key_val[1].strip().rstrip(',')
                        if val.endswith(' Hz'):
                            val = val[:-3].strip()
                        metadata[key] = val
                elif 'frequencies:' in line:
                    metadata['freq_list'] = line.split('frequencies:')[1].strip()
            else:
                if line.startswith('sample'):
                    data_start_line = i + 1
                else:
                    data_start_line = i
                break
    
    data = np.loadtxt(path, delimiter=',', skiprows=data_start_line)
    if len(data.shape) == 1:
        data = data.reshape(1, -1)
    
    i_col = data[:, 2]
    q_col = data[:, 3]
    
    if 'sample_rate' in metadata:
        sample_rate = int(metadata['sample_rate'])
    else:
        sample_rate = 8000
    
    return i_col, q_col, sample_rate, metadata

def plot_comparison():
    i_lut, q_lut, sr_lut, meta_lut = read_iq_csv('test5_lut_iq.csv')
    i_ifft, q_ifft, sr_ifft, meta_ifft = read_iq_csv('test5_ifft_iq.csv')
    
    if i_lut is None or i_ifft is None:
        return False
    
    fig = plt.figure(figsize=(16, 10))
    
    sr = sr_lut
    n = len(i_lut)
    time_ms = np.arange(n) / sr * 1000.0
    t_max = min(0.1, time_ms[-1])
    
    title = 'LUT vs IFFT Comparison\n'
    if 'sample_rate' in meta_lut:
        title += f"Sample Rate: {meta_lut['sample_rate']} Hz, "
    if 'num_samples' in meta_lut:
        title += f"Samples: {meta_lut['num_samples']}, "
    if 'num_frequencies' in meta_lut:
        title += f"Carriers: {meta_lut['num_frequencies']}\n"
    if 'freq_list' in meta_lut:
        fl = meta_lut['freq_list']
        if len(fl) > 80:
            fl = fl[:80] + '...'
        title += f"Freq: {fl}"
    fig.suptitle(title, fontsize=11, fontweight='bold')
    
    # Time domain I
    ax = plt.subplot(3, 2, 1)
    ax.plot(time_ms, i_lut, 'b-', linewidth=0.6, label='LUT I')
    ax.plot(time_ms, i_ifft, 'r--', linewidth=0.6, label='IFFT I')
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Amplitude')
    ax.set_title('Time Domain - I Component')
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8)
    ax.set_xlim([0, t_max])
    
    # Time domain Q
    ax = plt.subplot(3, 2, 2)
    ax.plot(time_ms, q_lut, 'b-', linewidth=0.6, label='LUT Q')
    ax.plot(time_ms, q_ifft, 'r--', linewidth=0.6, label='IFFT Q')
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Amplitude')
    ax.set_title('Time Domain - Q Component')
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8)
    ax.set_xlim([0, t_max])
    
    # Difference
    ax = plt.subplot(3, 2, 3)
    diff_i = i_lut - i_ifft
    diff_q = q_lut - q_ifft
    ax.plot(time_ms, diff_i, 'b-', linewidth=0.6, label='Diff I')
    ax.plot(time_ms, diff_q, 'r-', linewidth=0.6, label='Diff Q')
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Difference')
    ax.set_title(f'LUT vs IFFT Difference (max={np.max(np.abs(diff_i)):.2e})')
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8)
    ax.set_xlim([0, t_max])
    
    # Spectrum
    ax = plt.subplot(3, 2, 4)
    complex_lut = i_lut + 1j * q_lut
    complex_ifft = i_ifft + 1j * q_ifft
    fft_lut = 20 * np.log10(np.abs(np.fft.fft(complex_lut)) + 1e-12)
    fft_ifft = 20 * np.log10(np.abs(np.fft.fft(complex_ifft)) + 1e-12)
    freqs = np.fft.fftfreq(n, 1.0/sr)
    ax.plot(np.fft.fftshift(freqs), np.fft.fftshift(fft_lut), 'b-', linewidth=0.6, label='LUT')
    ax.plot(np.fft.fftshift(freqs), np.fft.fftshift(fft_ifft), 'r--', linewidth=0.6, label='IFFT')
    ax.set_xlabel('Frequency (Hz)')
    ax.set_ylabel('Power (dB)')
    ax.set_title('Complex Spectrum')
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8)
    ax.set_xlim([-sr/2, sr/2])
    ax.set_ylim([-100, np.max(fft_lut) + 10])
    
    # Constellation
    ax = plt.subplot(3, 2, 5)
    step = max(1, n // 2000)
    ax.scatter(i_lut[::step], q_lut[::step], s=1, alpha=0.5, label='LUT', c='b')
    ax.scatter(i_ifft[::step], q_ifft[::step], s=1, alpha=0.5, label='IFFT', c='r')
    ax.set_xlabel('I')
    ax.set_ylabel('Q')
    ax.set_title('IQ Constellation')
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8, markerscale=5)
    ax.set_aspect('equal')
    
    # Magnitude
    ax = plt.subplot(3, 2, 6)
    mag_lut = np.sqrt(i_lut**2 + q_lut**2)
    mag_ifft = np.sqrt(i_ifft**2 + q_ifft**2)
    ax.plot(time_ms, mag_lut, 'b-', linewidth=0.6, label='LUT')
    ax.plot(time_ms, mag_ifft, 'r--', linewidth=0.6, label='IFFT')
    ax.set_xlabel('Time (ms)')
    ax.set_ylabel('Magnitude')
    ax.set_title('Signal Magnitude')
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8)
    ax.set_xlim([0, t_max])
    
    plt.tight_layout()
    plt.savefig('test5_comparison.png', dpi=100)
    print("Saved: test5_comparison.png")
    plt.show()
    plt.close()
    
    return True

def plot_int16_comparison():
    i_lut, q_lut, sr, _ = read_iq_csv('test5_lut_iq_i16.csv')
    i_ifft, q_ifft, _, _ = read_iq_csv('test5_ifft_iq_i16.csv')

    if i_lut is None or i_ifft is None:
        return False

    n = len(i_lut)
    time_ms = np.arange(n) / sr * 1000.0
    t_max = min(0.1, time_ms[-1])

    fig = plt.figure(figsize=(16, 10))
    fig.suptitle('LUT vs IFFT — Int16 Normalized Comparison', fontsize=12, fontweight='bold')

    # Time domain I
    ax = plt.subplot(3, 2, 1)
    ax.plot(time_ms, i_lut, 'b-', linewidth=0.6, label='LUT I')
    ax.plot(time_ms, i_ifft, 'r--', linewidth=0.6, label='IFFT I')
    ax.set_xlabel('Time (ms)'); ax.set_ylabel('I (int16)')
    ax.set_title('Time Domain I'); ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8); ax.set_xlim([0, t_max])

    # Time domain Q
    ax = plt.subplot(3, 2, 2)
    ax.plot(time_ms, q_lut, 'b-', linewidth=0.6, label='LUT Q')
    ax.plot(time_ms, q_ifft, 'r--', linewidth=0.6, label='IFFT Q')
    ax.set_xlabel('Time (ms)'); ax.set_ylabel('Q (int16)')
    ax.set_title('Time Domain Q'); ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8); ax.set_xlim([0, t_max])

    # Spectrum
    ax = plt.subplot(3, 2, 3)
    complex_lut = i_lut + 1j * q_lut
    complex_ifft = i_ifft + 1j * q_ifft
    fft_lut = 20 * np.log10(np.abs(np.fft.fft(complex_lut)) + 1e-12)
    fft_ifft = 20 * np.log10(np.abs(np.fft.fft(complex_ifft)) + 1e-12)
    freqs = np.fft.fftfreq(n, 1.0/sr)
    ax.plot(np.fft.fftshift(freqs), np.fft.fftshift(fft_lut), 'b-', linewidth=0.6, label='LUT')
    ax.plot(np.fft.fftshift(freqs), np.fft.fftshift(fft_ifft), 'r--', linewidth=0.6, label='IFFT')
    ax.set_xlabel('Frequency (Hz)'); ax.set_ylabel('Power (dB)')
    ax.set_title('Spectrum'); ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8)
    ax.set_xlim([-sr/2, sr/2]); ax.set_ylim([-100, np.max(fft_lut) + 10])

    # Constellation
    ax = plt.subplot(3, 2, 4)
    step = max(1, n // 2000)
    ax.scatter(i_lut[::step], q_lut[::step], s=1, alpha=0.5, label='LUT', c='b')
    ax.scatter(i_ifft[::step], q_ifft[::step], s=1, alpha=0.5, label='IFFT', c='r')
    ax.set_xlabel('I'); ax.set_ylabel('Q')
    ax.set_title('IQ Constellation'); ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8, markerscale=5); ax.set_aspect('equal')

    # Magnitude
    ax = plt.subplot(3, 2, 5)
    mag_lut = np.sqrt(i_lut**2 + q_lut**2)
    mag_ifft = np.sqrt(i_ifft**2 + q_ifft**2)
    ax.plot(time_ms, mag_lut, 'b-', linewidth=0.6, label='LUT')
    ax.plot(time_ms, mag_ifft, 'r--', linewidth=0.6, label='IFFT')
    ax.set_xlabel('Time (ms)'); ax.set_ylabel('Magnitude')
    ax.set_title('Signal Magnitude'); ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8); ax.set_xlim([0, t_max])

    # Difference
    ax = plt.subplot(3, 2, 6)
    diff_i = i_lut - i_ifft
    diff_q = q_lut - q_ifft
    ax.plot(time_ms, diff_i, 'b-', linewidth=0.6, label='Diff I')
    ax.plot(time_ms, diff_q, 'r-', linewidth=0.6, label='Diff Q')
    ax.set_xlabel('Time (ms)'); ax.set_ylabel('Diff (int16)')
    ax.set_title(f'Difference (max I={np.max(np.abs(diff_i)):.0f})')
    ax.grid(True, alpha=0.3); ax.legend(fontsize=8)
    ax.set_xlim([0, t_max])

    plt.tight_layout()
    plt.savefig('test5_comparison_i16.png', dpi=100)
    print("Saved: test5_comparison_i16.png")
    plt.show()
    plt.close()

    return True

def main():
    print("Plotting LUT vs IFFT comparison...")
    try:
        if plot_comparison():
            print("  OK")
    except Exception as e:
        print(f"  ERROR: {e}")
    try:
        if plot_int16_comparison():
            print("  OK")
    except Exception as e:
        print(f"  ERROR: {e}")
    print("\nDone!")

if __name__ == '__main__':
    main()
