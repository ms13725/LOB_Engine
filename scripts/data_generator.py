import csv
import random

# --- Configuration ---
NUM_ORDERS = 15000  # [cite: 43]
PRICE_MIN = 9900
PRICE_MAX = 10100
QTY_MIN = 1
QTY_MAX = 100

def generate_data():
    """Generates random orders and writes to orders.csv"""
    print(f"Generating {NUM_ORDERS} orders...")
    
    with open('../data/orders.csv', 'w', newline='') as f:
        writer = csv.writer(f)
        # [cite_start]Header matching the spec requirements [cite: 43]
        writer.writerow(['id', 'side', 'price', 'qty'])
        
        for i in range(1, NUM_ORDERS + 1):
            side = random.choice([0, 1]) # 0=Buy, 1=Sell
            # Generate prices in a dense range to force matches
            price = random.randint(PRICE_MIN, PRICE_MAX)
            qty = random.randint(QTY_MIN, QTY_MAX)
            
            # Write row
            writer.writerow([i, side, price, qty])
            
    print(f"Success! Data written to 'orders.csv'.")

if __name__ == "__main__":
    generate_data()
