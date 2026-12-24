def main():
    comp = [0] * 60000
    count = 0
    for rep in range(60):
        for i in range(60000):
            comp[i] = 0
        count = 0
        for i in range(2, 60000):
            if not comp[i]:
                count += 1
                for j in range(i * i, 60000, i):
                    comp[j] = 1
    print(count)
main()
