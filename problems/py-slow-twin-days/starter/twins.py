import math


def distances(prices, length):
    """How different each earlier period is from the last one. This code is right, but slow."""
    if length < 2:
        raise ValueError("length must be at least 2")
    result = []
    for start in range(len(prices) - length + 1):
        total = 0.0
        for i in range(length):
            period = []
            for k in range(length):
                period.append(float(prices[start + k]))
            last = []
            for k in range(length):
                last.append(float(prices[len(prices) - length + k]))
            a = _normal(period)[i]
            b = _normal(last)[i]
            total = total + (a - b) ** 2
        result.append(math.sqrt(total))
    return result


def _normal(values):
    mean = sum(values) / len(values)
    deviation = math.sqrt(sum((v - mean) ** 2 for v in values) / len(values))
    if max(values) == min(values):
        return [0.0 for v in values]
    return [(v - mean) / deviation for v in values]
