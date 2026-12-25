// Functions given to functions, objects in a list
const people = [
  { name: "Ann", marks: [90, 80, 100] },
  { name: "Ben", marks: [60, 75] },
  { name: "Cy", marks: [88, 92, 79, 95] },
];
function average(xs) { return xs.reduce((a, b) => a + b, 0) / xs.length; }
for (const p of people) {
  const m = average(p.marks);
  console.log(`${p.name.padEnd(5)}${m.toFixed(1).padStart(6)} ${m >= 80 ? "good" : "fair"}`);
}
const best = people.filter(p => average(p.marks) > 80).map(p => p.name);
console.log(best.join(" and "), best.length);
const count = new Map();
for (const c of "mississippi") count.set(c, (count.get(c) || 0) + 1);
for (const [k, v] of count) console.log(k, v);
people.sort((a, b) => a.marks.length - b.marks.length);
console.log(people.map(p => p.name).join(","));
