"""Shapes that know their own size, and errors of a program's own."""
import math


class SizeError(ValueError):
    def __init__(self, what, size):
        super().__init__(f"{what} can't be {size}")
        self.size = size


class Shape:
    made = 0

    def __init__(self, name):
        self.name = name
        Shape.made += 1

    def area(self):
        raise NotImplementedError("area")

    def __repr__(self):
        return f"{type(self).__name__}({self.area():.2f})"

    def __lt__(self, other):
        return self.area() < other.area()


class Circle(Shape):
    def __init__(self, r):
        if r <= 0:
            raise SizeError("a circle", r)
        super().__init__("circle")
        self.r = r

    def area(self):
        return math.pi * self.r ** 2


class Box(Shape):
    def __init__(self, w, h):
        super().__init__("box")
        self._w, self.h = w, h

    @property
    def w(self):
        return self._w

    @w.setter
    def w(self, v):
        if v < 0:
            raise SizeError("a side", v)
        self._w = v

    @staticmethod
    def square(s):
        return Box(s, s)

    @classmethod
    def kind(cls):
        return cls.__name__.lower()

    def area(self):
        return self.w * self.h

    def __eq__(self, other):
        return isinstance(other, Box) and (self.w, self.h) == (other.w, other.h)

    def __add__(self, other):
        return Box(self.w + other.w, max(self.h, other.h))


shapes = [Circle(1), Box(2, 3), Box.square(1.5), Circle(0.5)]
print(sorted(shapes))
print(min(shapes), max(shapes).name, Shape.made)
b = shapes[1] + shapes[2]
print(b, b == Box(3.5, 3), b != Box(3, 3), Box.kind(), b.kind())
b.w = 10
print(b.area())
for bad in (0, -2):
    try:
        Circle(bad)
    except SizeError as e:
        print("no:", e, e.size, isinstance(e, ValueError))
try:
    b.w = -1
except ValueError as e:
    print(repr(e))
finally:
    print("done", b.w)
try:
    Shape("none").area()
except Exception as e:
    print(type(e).__name__, e)
