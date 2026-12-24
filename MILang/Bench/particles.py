class P:
    __slots__ = ("x", "y", "vx", "vy")
    def __init__(self):
        self.x = 0; self.y = 0; self.vx = 0; self.vy = 0
def main():
    ps = [P() for _ in range(1000)]
    for i in range(1000):
        ps[i].x = i; ps[i].y = i * 2; ps[i].vx = i % 7 - 3; ps[i].vy = i % 5 - 2
    for step in range(3000):
        for i in range(1000):
            p = ps[i]
            p.x += p.vx; p.y += p.vy
            if p.x < 0 or p.x > 10000: p.vx = -p.vx
            if p.y < 0 or p.y > 10000: p.vy = -p.vy
    t = 0
    for i in range(1000):
        t += ps[i].x + ps[i].y
    print(t)
main()
