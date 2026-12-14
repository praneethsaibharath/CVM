"""Equivalent integer workloads, measured in-process."""
from statistics import median
from time import perf_counter_ns
import platform

def count():
    n = 10000
    while n > 0:
        n -= 1
    return n

def nested():
    s = i = 0
    while i < 50:
        j = 0
        while j < 50:
            s += i*j
            j += 1
        i += 1
    return s

def prime():
    count = 0
    for n in range(2, 150):
        p, d = True, 2
        while d*d <= n:
            if n % d == 0:
                p = False
            d += 1
        count += p
    return count

def collatz():
    n, k = 97, 0
    while n != 1:
        n = n//2 if n%2 == 0 else 3*n+1
        k += 1
    return k

def gcd():
    a, b = 1071, 462
    while b:
        a, b = b, a%b
    return a

def digits():
    n, s = 123456789, 0
    while n:
        s += n%10
        n //= 10
    return s

def constants():
    return 2*(3+4)+5*(6+7)-8//2

print(platform.python_version())
for fn in (count, nested, prime, collatz, gcd, digits, constants):
    samples = []
    for _ in range(15):
        start = perf_counter_ns()
        result = fn()
        samples.append((perf_counter_ns()-start)/1000)
    print(fn.__name__, result, median(samples), "us")
