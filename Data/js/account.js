// Classes, getters, errors of a program's own
class Account {
  static made = 0
  log = []
  constructor(owner, balance = 0) {
    this.owner = owner
    this._balance = balance
    Account.made++
  }
  get balance() { return this._balance }
  set balance(v) { if (v < 0) throw new RangeError(`too little: ${v}`); this._balance = v }
  pay(n) { this.balance -= n; this.log.push(['paid', n]); return this }
  static compare(a, b) { return a.balance - b.balance }
  toString() { return `${this.owner}: ${this._balance.toFixed(2)}` }
}
class Savings extends Account {
  constructor(owner, balance, rate) { super(owner, balance); this.rate = rate }
  pay(n) { if (n > 50) { throw new Error('too much at once') } return super.pay(n) }
  grow(years) { for (let i = 0; i < years; i++) this.balance *= 1 + this.rate; return this }
}
const a = new Account('Ann', 100), b = new Savings('Ben', 200, 0.05)
a.pay(30).pay(20)
b.grow(2).pay(10)
console.log(String(a), `${b}`, Account.made)
console.log(a.log, a.log.length, [b, a].sort(Account.compare).map(x => x.owner))
for (const f of [() => a.pay(1000), () => b.pay(60), () => b.nothing.at, () => nowhere, () => a.fly()]) {
  try { f() } catch (e) { console.log(e.name, '|', e.message, e instanceof RangeError, e instanceof Error) } finally { a.log = [] }
}
console.log(b instanceof Account, a instanceof Savings, typeof a, typeof Account, a.constructor.name)
console.log(a, { p: { q: { r: { s: 1 } } } }, [undefined, null, 'x'])
