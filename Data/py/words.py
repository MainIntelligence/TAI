# Counting words, with maps, sets and texts put together
text = """The quick brown fox jumps over the lazy dog.
The dog sleeps; the fox does not."""

counts = {}
for word in text.lower().replace(".", "").replace(";", "").split():
    counts[word] = counts.get(word, 0) + 1

for word, n in sorted(counts.items(), key=lambda p: (-p[1], p[0]))[:4]:
    print(f"{word:<6}|{n:>3}|{n / len(counts):.1%}")

by_len = {}
for w in counts:
    by_len.setdefault(len(w), []).append(w)
print(by_len)
print({k: sorted(v) for k, v in by_len.items() if k > 3})
print(sorted({w[0] for w in counts}), len({w[-1] for w in counts}))
print(" ".join(w.capitalize() for w in "not all who wander".split()))
print("abc"[::-1], "hello"[1:-1], "a,b,,c".split(","), "  x ".strip() + "|")
print("%" in "50%", "z" not in "abc", "banana".count("an"), "banana".find("nan"))
print([(i, c) for i, c in enumerate("abc", 1)], list(zip("ab", [1, 2, 3])))
print(repr("it's"), repr('say "hi"'), repr("tab\there"), "\u00e9t\u00e9", len("\u00e9t\u00e9"))
first, *middle, last = [1, 2, 3, 4, 5]
print(first, middle, last)
a, b = 1, 2
a, b = b, a + b
print(a, b, (1,), (), [[]] * 2, {1: (2, 3)}, {1, 2} | {3}, {1, 2} & {2, 5}, set())
print("{} is {:>5.2f} and {name!r}".format("pi", 3.14159, name="x"), "-".join(["a"]))
