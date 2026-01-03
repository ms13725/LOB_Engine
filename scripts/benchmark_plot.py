import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

def analyze_performance():
    # Load Data (Latencies are in Nanoseconds)
    try:
        df = pd.read_csv('../data/latencies.csv', header=None, names=['ns'])
    except FileNotFoundError:
        print("Error: latencies.csv not found. Run the C++ engine first.")
        return

    # Convert to Microseconds
    df['us'] = df['ns'] / 1000.0

    # Calculate Statistics
    p50 = df['us'].quantile(0.50)
    p99 = df['us'].quantile(0.99)
    p99_9 = df['us'].quantile(0.999)
    max_lat = df['us'].max()

    print(f"--- Performance Report ---")
    print(f"Total Orders: {len(df)}")
    print(f"Median Latency: {p50:.3f} us")
    print(f"99th Percentile: {p99:.3f} us")
    print(f"Max Latency:    {max_lat:.3f} us")

    if p99 < 5.0:
        print("SUCCESS: 99th percentile is < 5us")
    else:
        print("WARNING: Latency target missed!")

    plt.figure(figsize=(10, 6))
    plt.hist(df['us'], bins=100, color='skyblue', edgecolor='black', range=(0, 10))
    plt.axvline(p99, color='red', linestyle='dashed', linewidth=1, label=f'99th %: {p99:.2f}us')
    plt.title('Order Matching Latency Distribution')
    plt.xlabel('Latency (microseconds)')
    plt.ylabel('Frequency')
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.savefig('../data/latency_histogram.png')
    print("Chart saved to 'latency_histogram.png'")

if __name__ == "__main__":
    analyze_performance()
