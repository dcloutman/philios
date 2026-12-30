# `String` Data Type

`String` stores text as a sequence of bytes. Write string literals inside double quotes on one line. The escape sequences `\\`, `\"`, `\n`, and `\t` represent a backslash, a double quote, a line break, and a tab.

```philios
function main (): Integer:
    let greeting: String = "Hello, Philios!"
    echo(greeting)
    return 0
```

Strings are immutable. The equality operators compare their contents.

For the full rules, see the [String reference](../../../../reference/types/String.md).

