def main():
    a = [0] * 5000
    seed = 12345
    for i in range(5000):
        seed = (seed * 1103515245 + 12345) % 2147483648
        a[i] = seed % 100000
    for i in range(5000):
        for j in range(4999 - i):
            if a[j] > a[j + 1]:
                t = a[j]; a[j] = a[j + 1]; a[j + 1] = t
    print(a[0]); print(a[2500]); print(a[4999])
main()
