# Z language specification 1.0.0

<img src="../assets/z-logo.png" alt="Official Z Programming Language logo" width="96">

A program consists of top-level imports, functions, structures and literal constants. An executable program must define exactly one `func main(): i32`. A relocatable object can be compiled from source without an entry function. Its return value is passed to Linux as the exit status. The shell observes the low eight bits.

```z
const LIMIT: i32 = 10;

func add(a: i32, b: i32): i32 {
    return a + b;
}

func main(): i32 {
    var i: i32 = 0;
    while i < LIMIT {
        if i == 5 {
            print("halfway");
        } else {
            print(i);
        }
        i = add(i, 1);
    }
    return 0;
}
```

## Lexical rules

Names match `[A-Za-z_][A-Za-z0-9_]*` and are case-sensitive. Keywords are `func var const if else while return true false struct import extern break continue for in as`. The built-ins `print` and `exit` cannot be redeclared. Type names are interpreted in annotations. Whitespace, line comments beginning with `//` and non-nesting `/* ... */` comments separate tokens.

Decimal integers contain digits only. A minus sign is a unary operator. Double quotes enclose a byte string. Single quotes enclose one byte. Escapes include `\n`, `\r`, `\t`, `\0`, `\\`, `\"` and `\'`. Raw line feeds and raw NUL bytes are forbidden in literals. UTF-8 strings are preserved as bytes.

## Grammar

Brackets mark optional elements, braces mark repetition and quoted symbols denote tokens. The precedence table below resolves expression grouping.

```ebnf
program    = { function | constant | structure | import | external } ;
import     = "import" string ";" ;
structure  = "struct" name "{" { name ":" type ";" } "}" ;
type       = name | "*" type | "[" number "]" type ;
function   = "func" name "(" [ parameter { "," parameter } ] ")" ":" type block ;
external   = "extern" "func" name "(" [ parameter { "," parameter } ] ")" ":" type ";" ;
parameter  = name ":" type ;
constant   = "const" name ":" type "=" expression ";" ;
block      = "{" { statement } "}" ;
statement  = block | constant | "var" name ":" type [ "=" expression ] ";"
           | expression "=" expression ";" | call ";" | "return" [ expression ] ";"
           | conditional | "while" expression block | range_loop
           | "break" ";" | "continue" ";" ;
range_loop  = "for" name ":" type "in" expression ".." expression block ;
conditional = "if" expression block [ "else" ( block | conditional ) ] ;
call       = name "(" [ expression { "," expression } ] ")" ;
expression = primary | ( "!" | "-" | "~" | "&" | "*" ) expression | expression binary expression | expression "as" type ;
primary    = number | string | character | "true" | "false" | name | call
           | "(" expression ")" | primary "[" expression "]" | primary "." name ;
```

Top-level constant initializers must be literals, optionally negated for signed integers. Local initializers may be expressions. A declaration becomes visible after its initializer. Each block introduces a lexical scope. An inner block can shadow an outer name. Parameters and the function body share a scope. Only `var` bindings allow reassignment. Functions may call later definitions or recurse.

## Source modules

Use `import "relative/path.z";` at the top level. Paths resolve relative to the canonical location of the importing file. Each canonical file loads once, including through transitive imports. An import cycle is a compile-time error. All files contribute functions, constants and types to a shared namespace. Place imports before code that uses their structure types. The combined program must contain exactly one entry function.

## Types and operators

| Type | Meaning |
| --- | --- |
| i8, i16, i32, i64 | Signed two's complement integers of the specified width |
| u8, u16, u32, u64 | Unsigned integers of the specified width |
| isize, usize | Distinct signed and unsigned 64-bit types on this target |
| bool | true or false |
| char | One byte |
| str | Immutable reference to a length-prefixed byte string with static lifetime |
| void | Function result with no value |

Numeric literals take the required integer type from their context or a typed operand and default to i32. A literal outside that type's range is an error. Variables of different types require an explicit conversion, which is currently unsupported. Conditions require bool. The names f32 and f64 are reserved for future type support and are rejected as types.

| Precedence, highest first | Operand rules |
| --- | --- |
| Postfix indexing and field access | Array locations and structure fields |
| Unary `-`, `!`, `~`, `&`, `*` | Negation, complement, address and dereference |
| `as` | Explicit integer and char conversion |
| `*`, `/`, `%` | Matching integers |
| `+`, `-` | Matching integers |
| `<<`, `>>` | Matching integers, shift count reduced modulo the type width |
| `<`, `<=`, `>`, `>=` | Matching integers |
| `==`, `!=` | Matching integers, bool, char or pointers |
| `&` | Matching integers |
| `^` | Matching integers |
| `\|` | Matching integers |
| `&&` | Booleans, skip right operand if left is false |
| `\|\|` | Booleans, skip right operand if left is true |

Binary operators associate to the left. Prefix operators group from the right. Right shift sign-extends signed integers. Use `value as Type` to convert integers or `char`. A conversion preserves the low bits of the mathematical value at the destination width. A signed destination interprets those bits as a two's-complement value. For example, `255 as i8` is -1 and `-1 as u8` is 255. Integer literals inside a conversion default to i32 when no narrower expression context applies. Assignment is a statement. Arguments and operands evaluate left to right. Integer operations wrap to the declared width. Signed division truncates toward zero. Remainders have the dividend's sign. The signed minimum divided by -1 wraps to the minimum with zero remainder. Division or remainder by zero traps at runtime.

## Functions and built-ins

All parameters and return types are explicit. A void function can fall through, use a bare return or return a void call. Every path through a value-returning function must return or call exit. The checker treats loops conservatively, even when the condition is always true. Inside a loop, `break` exits the nearest loop. In a `while` loop, `continue` reevaluates the condition. In a range loop it advances the counter.

`for i: i32 in start .. end { ... }` evaluates both bounds once, from left to right. Both must match the declared integer type. The counter is local to the loop and read-only. It starts at the first bound and advances by one while it is below the second bound. Equal or reversed bounds produce no iterations.

- `print(value)` writes a string, character, boolean or decimal integer to standard output followed by a line feed. Booleans print as true or false.
- `exit(status)` terminates the process with an i32 status.

Both built-ins have type void. Additional runtime functions support [command-line arguments, text and I/O](cli-programs.md). External declarations use the platform C calling convention. See [calling C functions](interop.md). See [the runtime](../runtime/linux-x86_64/runtime.asm).

## Implementation limits

One entry file per invocation, up to 64 files including imports, 1 MiB per file, 4 MiB total, 4096 bytes per token and 255 bytes per identifier. The parser limits recursive nesting to 128 levels and rejects binary expression trees deeper than 256. Diagnostics stop at the first error and use one-based byte columns. Deep runtime recursion may exhaust the process stack. String comparison, indexing, concatenation, pointer conversions, floating point, and heap allocation are unavailable. See [pointers, arrays and structures](memory.md) for addressable types and their limits.
