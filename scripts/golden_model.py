import csv
import heapq

def match_orders():
    """Reads orders.csv and generates expected_trades.csv using standard logic."""
    print("Running Golden Model matching logic...")
    
    # Load Orders
    try:
        with open('../data/orders.csv', 'r') as f:
            reader = csv.reader(f)
            next(reader) # Skip header
            # Convert to list of typed values
            orders = [[int(row[0]), int(row[1]), int(row[2]), int(row[3])] for row in reader]
    except FileNotFoundError:
        print("Error: 'orders.csv' not found. Run data_generator.py first.")
        return

    # Data Structures: Heapq is a Min-Heap by default
    bids = [] # We will store (-price, timestamp, order_id, qty) to simulate Max-Heap
    asks = [] # We will store (price, timestamp, order_id, qty)
    trades = []

    for row in orders:
        oid, side, price, qty = row
        # Use order ID as a proxy for timestamp since they are sequential
        
        if side == 0: # BUY ORDER
            # Look at Asks (Lowest Price First)
            while qty > 0 and asks:
                best_ask_price, _, best_ask_id, best_ask_qty = asks[0]
                
                # Check Price Compatibility
                if price >= best_ask_price:
                    trade_qty = min(qty, best_ask_qty)
                    
                    # Record Trade
                    trades.append([oid, best_ask_id, best_ask_price, trade_qty])
                    
                    qty -= trade_qty
                    
                    # Update the Resting Order
                    if best_ask_qty > trade_qty:
                        # Update quantity in place (pop then push modified)
                        heapq.heappop(asks)
                        heapq.heappush(asks, (best_ask_price, best_ask_id, best_ask_id, best_ask_qty - trade_qty))
                    else:
                        # Fully filled, remove it
                        heapq.heappop(asks)
                else:
                    break # No more matches possible
            
            # If quantity remains, add to Book
            if qty > 0:
                # Push negative price to simulate Max-Heap behavior
                heapq.heappush(bids, (-price, oid, oid, qty))
                
        else: # SELL ORDER
            # Look at Bids (Highest Price First)
            while qty > 0 and bids:
                best_bid_neg_price, _, best_bid_id, best_bid_qty = bids[0]
                best_bid_price = -best_bid_neg_price
                
                # Check Price Compatibility
                if price <= best_bid_price:
                    trade_qty = min(qty, best_bid_qty)
                    
                    # Record Trade
                    trades.append([best_bid_id, oid, best_bid_price, trade_qty])
                    
                    qty -= trade_qty
                    
                    # Update the Resting Order
                    if best_bid_qty > trade_qty:
                        heapq.heappop(bids)
                        heapq.heappush(bids, (-best_bid_price, best_bid_id, best_bid_id, best_bid_qty - trade_qty))
                    else:
                        heapq.heappop(bids)
                else:
                    break
            
            if qty > 0:
                heapq.heappush(asks, (price, oid, oid, qty))

    # [cite_start]Write Output [cite: 45]
    with open('../data/expected_trades.csv', 'w', newline='') as f:
        writer = csv.writer(f, lineterminator='\n')
        writer.writerow(['buy_id', 'sell_id', 'price', 'qty'])
        
        # Sort for deterministic comparison: Primary Key=BuyID, Secondary=SellID
        trades.sort(key=lambda x: (x[0], x[1]))
        
        writer.writerows(trades)

    print(f"Done. Generated {len(trades)} trades in 'expected_trades.csv'.")

if __name__ == "__main__":
    match_orders()
