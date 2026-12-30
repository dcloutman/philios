# Language Reference: `Object` Type

`Object` accepts any non-`null` runtime value. It is declared as `Object`.

| Runtime class accepted by `Object` |
|---|
| `Integer` |
| `String` |
| `Function` |
| `Boolean` |
| `Symbol` |
| `Float` |

- In this version, no plain `Object` instance can be created directly.
- A value with a declared type of `Object` keeps its runtime class. Use `typeof()` to read it. See [Functions](../functions.md).
