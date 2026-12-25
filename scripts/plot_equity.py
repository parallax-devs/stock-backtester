import sys
import matplotlib.pyplot as plt
import pandas as pd
import matplotlib.ticker as mticker

stock = sys.argv[1] if len(sys.argv) > 1 else "RELIANCE_NS"
csv_file = f"results/{stock}_equity.csv"
png_file = f"results/{stock}_equity.png"

df = pd.read_csv(csv_file, parse_dates = ["Date"])
lines = [
    ("BuyAndHold", "Buy and hold", "#666666", "--"),
    ("SMA",        "SMA crossover", "#257de0", "-"),
    ("RSI",        "RSI",           "#f47230", "-"),
]

fig, ax = plt.subplots(figsize=(10, 5.5))

for column, label, color, style in lines:
    ax.plot(df["Date"], df[column], color=color, linestyle=style, linewidth=2, label=label)
    last_value = df[column].iloc[-1]
    ax.annotate(f"{label}  ₹{last_value:,.0f}",
                xy=(df["Date"].iloc[-1], last_value),
                xytext=(8, 0), textcoords="offset points",
                va="center", fontsize=10, color="#191919")

ax.axhline(100000, color="#cccccc", linewidth=1, zorder=0)

first_year = df["Date"].dt.year.min()
last_year = df["Date"].dt.year.max()
ax.set_title(f"{stock}: growth of ₹1,00,000 ({first_year}–{last_year})", loc="left", fontsize=14, color="#191919")
ax.set_ylabel("Portfolio value (₹)", color="#666666")
ax.yaxis.set_major_formatter(mticker.FuncFormatter(lambda v, _: f"₹{v:,.0f}"))
ax.grid(axis="y", color="#eeeeee")
ax.spines[["top", "right"]].set_visible(False)
ax.spines[["left", "bottom"]].set_color("#cccccc")
ax.tick_params(colors="#666666")
ax.legend(loc="upper left", frameon=False)

plt.tight_layout()
plt.savefig(png_file, dpi=150, bbox_inches="tight")
print(f"Saved chart to {png_file}")