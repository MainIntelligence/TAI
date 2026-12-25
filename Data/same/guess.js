// Looking for a number by halves
function find(list, x) {
  let low = 0, high = list.length - 1, steps = 0;
  while (low <= high) {
    const mid = Math.floor((low + high) / 2);
    steps++;
    if (list[mid] === x) { console.log(`found ${x} at ${mid} after ${steps}`); return mid; }
    if (list[mid] < x) low = mid + 1;
    else high = mid - 1;
  }
  return -1;
}
const odd = [1, 3, 5, 7, 9, 11, 13, 15, 17, 19];
console.log(find(odd, 13), find(odd, 4));
let sum = 0;
for (const x of odd) sum += x;
console.log("sum", sum, "mean", sum / odd.length);
