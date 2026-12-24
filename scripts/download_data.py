import sys
import yfinance as yf

ticker = sys.argv[1] if len(sys.argv) > 1 else "RELIANCE.NS"
start = "2020-01-01"
end = "2025-12-31"

print (f"Downloading {ticker} from {start} to {end}...")
df = yf.download(ticker, start=start, end=end, auto_adjust=True, progress=False)

if df.empty:
    print("No data returned. Check ticker symbol or your internet connection.")
    sys.exit(1)

df.columns = df.columns.get_level_values(0)
df = df[["Open", "High", "Low",  "Close", "Volume"]]
df.index = df.index.strftime("%Y-%m-%d")
df.index.name = "Date"

filename = "data/" + ticker.replace(".", "_").replace("^", "") + ".csv"
df.to_csv(filename, float_format = "%.2f")
print(f"Saved {len(df)} rows to {filename}")
