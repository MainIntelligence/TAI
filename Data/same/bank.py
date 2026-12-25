# Kinds of a program's own, one under another, and errors caught
class Account:
    def __init__(self, owner, balance=0):
        self.owner = owner
        self.balance = balance

    def pay(self, n):
        if n > self.balance:
            raise ValueError(f"{self.owner} has only {self.balance}")
        self.balance -= n
        return self

    def __str__(self):
        return f"{self.owner}: {self.balance}"


class Savings(Account):
    def __init__(self, owner, balance, rate):
        super().__init__(owner, balance)
        self.rate = rate

    def grow(self, years):
        for _ in range(years):
            self.balance += self.balance * self.rate // 100


ann = Account("Ann", 100)
ben = Savings("Ben", 1000, 5)
ann.pay(30).pay(20)
ben.grow(3)
print(ann)
print(ben, isinstance(ben, Account), isinstance(ann, Savings))
for who in [ann, ben]:
    try:
        who.pay(500)
        print("paid", who.balance)
    except ValueError as e:
        print("no:", e)
    finally:
        print("done with", who.owner)
