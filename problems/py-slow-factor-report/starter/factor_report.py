import pandas as pd


# This code is correct, but slow.
def factor_report(data):
    result = pd.DataFrame(columns=["shares", "spread"], dtype=float)
    all_dates = []
    for i in range(len(data)):
        d = data.iloc[i]["date"]
        if d not in all_dates:
            all_dates.append(d)
    all_dates.sort()
    for d in all_dates:
        l = []
        for i, row in data.iterrows():
            if row["date"] == d:
                s = 0
                n = 0
                for j, row2 in data.iterrows():
                    if row2["date"] == d and row2["sector"] == row["sector"]:
                        s = s + row2["signal"]
                        n = n + 1
                l.append([row["signal"] - s / n, row["symbol"], row["next_return"]])
        # sort: small signal first, then name
        for a in range(len(l)):
            for b in range(len(l) - 1):
                if l[b][0] > l[b + 1][0] or (l[b][0] == l[b + 1][0] and l[b][1] > l[b + 1][1]):
                    tmp = l[b]
                    l[b] = l[b + 1]
                    l[b + 1] = tmp
        k = int(len(l) / 5)
        if k == 0:
            k = 1
        low = 0
        high = 0
        for a in range(len(l)):
            if a < k:
                low = low + l[a][2]
            if a >= len(l) - k:
                high = high + l[a][2]
        result.loc[d] = [len(l), high / k - low / k]
    return result
