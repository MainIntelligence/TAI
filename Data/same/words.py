# Counting words with a map, and putting them in order
text = "the cat saw the dog and the dog saw the bird"
counts = {}
for word in text.split():
    counts[word] = counts.get(word, 0) + 1
for word in sorted(counts):
    print(f"{word:<5}{counts[word]:>3}")
longest = max(counts, key=lambda w: len(w))
print(longest, len(counts), "cat" in counts, "cow" in counts)
print(", ".join(w.upper() for w in counts if counts[w] > 1))
print([len(w) for w in counts], list(range(3)))
