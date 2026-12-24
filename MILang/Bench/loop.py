def main():
    s = 0
    for i in range(20000000):
        s = (s + i * 3) % 1000003
    print(s)
main()
