// Numbers and nothing else: what every language can say
function digits(n) {
  let s = 0;
  while (n > 0) {
    s += n % 10;
    n = Math.floor(n / 10);
  }
  return s;
}
function power(b, e) {
  let r = 1;
  for (let i = 0; i < e; i++) r *= b;
  return r;
}
let i = 0;
do {
  console.log(i, digits(i * 37), power(2, i));
  i++;
} while (i < 6);
console.log(digits(98765));
