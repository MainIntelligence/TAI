// Kinds with doings of their own
class Shape {
  constructor(name) { this.name = name; }
  area() { return 0; }
  toString() { return `${this.name} of ${this.area().toFixed(2)}`; }
}
class Circle extends Shape {
  constructor(r) { super("circle"); this.r = r; }
  area() { return Math.PI * this.r ** 2; }
}
class Box extends Shape {
  constructor(w, h) { super("box"); this.w = w; this.h = h; }
  area() { return this.w * this.h; }
  static square(s) { return new Box(s, s); }
}
const shapes = [new Circle(1), new Box(2, 3), Box.square(1.5)];
let all = 0;
for (const s of shapes) { console.log(String(s)); all += s.area(); }
console.log(all.toFixed(3), shapes[1] instanceof Shape);
try {
  if (all > 5) throw new Error("too big");
  console.log("fine");
} catch (e) {
  console.log("caught", e.message);
}
