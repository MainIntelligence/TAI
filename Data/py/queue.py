# Functions kept as values, names from round them, and what happens on the way out
def counter(start=0, *, by=1):
    n = start

    def step(times=1):
        nonlocal n
        n += by * times
        return n

    return step


a, b = counter(), counter(10, by=-2)
print(a(), a(), a(3), b(), b(2))


def show(*args, sep="-", **more):
    return sep.join(str(x) for x in args) + str(more)


print(show(1, 2, 3), show("a", sep="+", x=1), show(*[1, 2], **{"y": 2}))


def walk(tree):
    if isinstance(tree, list):
        for t in tree:
            yield from walk(t)
    else:
        yield tree


print(list(walk([1, [2, [3, 4], []], 5])))


def leave(how):
    log = []
    for i in range(3):
        try:
            if how == "break" and i == 1:
                break
            if how == "continue" and i == 1:
                continue
            if how == "raise" and i == 1:
                raise KeyError(how)
            if how == "return" and i == 1:
                return log + ["returned"]
            log.append(i)
        except KeyError as e:
            log.append(f"caught {e}")
        else:
            log.append("fine")
        finally:
            log.append("out")
    else:
        log.append("all")
    return log


for how in ("break", "continue", "raise", "return", "none"):
    print(how, leave(how))
total = 0


def add(n):
    global total
    total += n


for i in range(5):
    add(i)
print(total)
grid = [[(r, c) for c in range(2)] for r in range(2)]
grid[0][1] = "x"
print(grid, [y for x in grid for y in x if y != "x"])
fs = [lambda: i for i in range(3)]
print([f() for f in fs])
d = {"a": 1}
d["b"] = d.pop("a") + 1
del d["b"]
print(d, bool(d), len(d))
xs = [3, 1, 2]
ys = xs
ys += [0]
xs.sort(reverse=True)
print(xs is ys, ys, xs[-1], xs[1:3])
xs[1:2] = [7, 8, 9]
del xs[0]
print(xs)
for bad in (lambda: [][0], lambda: {}["k"], lambda: 1 / 0, lambda: "a" + 1, lambda: int("x"), lambda: None.x, lambda: nope):
    try:
        bad()
    except Exception as e:
        print(type(e).__name__ + ":", e)
