# What everyone writes first
def fizz(n):
    if n % 15 == 0:
        return "FizzBuzz"
    if n % 3 == 0:
        return "Fizz"
    if n % 5 == 0:
        return "Buzz"
    return ""


for i in range(1, 16):
    word = fizz(i)
    if word == "":
        print(i)
    else:
        print(word)

total = 0
for i in range(10, 0, -3):
    total += i * i
print("total", total)
