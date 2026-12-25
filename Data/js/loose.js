// What JavaScript does with values that aren't of a kind
console.log(1 + '2', '3' * '4', '5' - 2, true + 1, null + 1, undefined + 1, [] + [], [1, 2] + '', {} + '')
console.log(1 == '1', 1 === '1', null == undefined, null === undefined, NaN == NaN, [1] == 1, '' == 0)
console.log(7 / 2, -7 / 2, -7 % 3, 7 % -3, 1 / 0, -1 / 0, 0 / 0, 2 ** 53 + 1, 0.1 + 0.2)
console.log(5 | 0, ~~-7.9, 2 ** 31 | 0, -1 >>> 0, 1 << 31, 1e21, 1e-7, 123456789012345680000, -0, [-0])
console.log(typeof null, typeof undefined, typeof nothing, typeof 1, typeof 'a', typeof (() => 1), typeof [])
console.log('b' > 'a', '10' < '9', 10 < 9, '10' < 9, null >= 0, undefined >= 0)
console.log(0 || 'or', 0 ?? 'nullish', '' && 1, null?.x, [0, 1].length && 'yes', !!'0', !!'')
var x = 1
{ let x = 2; { x++; console.log(x) } }
console.log(x, hoisted, later(3))
var hoisted = 5
function later(n) { return n * x }
const fs = []
for (let i = 0; i < 3; i++) fs.push(() => i)
console.log(fs.map(f => f()))
var gs = []
for (var i = 0; i < 3; i++) gs.push(() => i)
console.log(gs.map(f => f()), i++ + ++i, i)
switch (3) { case 1: console.log('one'); case 3: console.log('three'); case 4: console.log('four'); break; default: console.log('none') }
outer: for (const r of [1, 2, 3]) { for (const c of [1, 2, 3]) { if (c == 2) continue outer; if (r == 3) break outer; console.log(r, c) } }
let s = 0, k = 5
do { s += k } while (--k)
console.log(s, (1, 2), [3, 1, 10, 2].sort(), [3, 1, 10, 2].sort((a, b) => a - b))
const t = [1, 2, 3]
t[5] = 6
t.length
console.log(t.length, t[4], parseInt('42px'), Number('42px'), Number(''), parseFloat('3.14abc'), (255).toString(16), (3.14159).toFixed(2))
