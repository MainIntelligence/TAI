/* Lists, objects, maps, and taking them apart */
const people = [
  { name: 'Ann', age: 31, langs: ['en', 'fr'] },
  { name: 'Ben', age: 25, langs: ['en'] },
  { name: 'Cy', age: 40, langs: ['fr', 'de', 'en'] },
]
const byLang = {}
for (const { name, langs: [first, ...others], age: years = 0 } of people) {
  (byLang[first] ??= []).push(name)
  console.log(`${name.padEnd(5, '.')}${String(years).padStart(4)}`, others)
}
console.log(byLang, Object.keys(byLang), Object.entries(byLang).length)
console.log(people.filter(p => p.age > 30).map(({ name }) => name).join(' & '), people.reduce((t, p) => t + p.age, 0))
const older = { ...people[1], age: 26, 'home town': 'Lyon' }
const { age, ...rest } = older
console.log(older, age, rest, 'name' in older, delete older.name, older.name)
const m = new Map([['a', 1], ['b', 2]]), u = new Set('mississippi')
m.set('c', 3).delete('a')
console.log(m, u, m.get('b'), m.has('a'), u.size, [...u].join(''), [...m.keys()])
for (const [k, v] of m) console.log(k, v)
for (const k in { x: 1, 2: 'two', 1: 'one' }) console.log(k)
function* range(a, b = Infinity, by = 1) { for (let i = a; i < b; i += by) yield i }
const it = range(0, 3)
console.log([...range(1, 10, 3)], it.next(), it.next(), it.next(), it.next())
const sum = (...ns) => ns.reduce((a, b) => a + b, 0)
console.log(sum(), sum(1, 2, 3), sum(...[4, 5], 6), Math.max(...[3, 9, 2]))
console.log([1, [2, [3, [4]]]].flat(), [1, 2, 3, 4].slice(-2), [1, 2, 3].includes(2), [5, 6].indexOf(7), Array.from({ length: 3 }, (_, i) => i * i))
const list = [1, 2, 3, 4, 5]
console.log(list.splice(1, 2, 'a', 'b', 'c'), list, list.find(x => x > 3), list.reverse())
console.log(JSON.stringify({ a: [1, 'x', null], b: { c: true }, d: undefined }), JSON.parse('{"q":[1,2,{"z":"w"}]}').q[2].z, JSON.stringify([1, { a: 2 }], null, 2))
console.log('a-b-c'.split('-'), 'Hello'.toUpperCase().charAt(1), 'abc'.at(-1), 'x'.repeat(3), ' t '.trim(), 'aXbX'.replace('X', '_'), '\u{1F600}'.length)
console.log(people)
let [p, q = 7] = [1]; [p, q] = [q, p]
console.log(p, q)
const counter = () => { let n = 0; return { up: () => ++n, get value() { return n } } }
const c = counter(); c.up(); c.up()
console.log(c.value, c)
