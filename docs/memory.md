# Pointers, arrays and structures

<img src="../assets/z-logo.png" alt="Official Z Programming Language logo" width="96">

```z
struct Sample {
    readings: [3]i16;
}

func set(reading: *i16): void {
    *reading = 42;
}

func main(): i32 {
    var sample: Sample;
    set(&sample.readings[1]);
    print(sample.readings[1]);
    return 0;
}
```

A type written `*T` holds an address of a value of type T. Prefix `&` takes the address of a mutable variable, an array element, a field or a dereference. Prefix `*` reads through a pointer or forms a destination for assignment. Pointers of the same type support equality and inequality. Pointers have no arithmetic, lifetime checks or automatic dereferencing. Dereferencing a null pointer or using a pointer after its storage expires is invalid.

The type `[N]T` stores N elements of type T, where N is a positive decimal literal. Indexing accepts integers and checks the index at runtime. A negative index or an index at least N terminates the process with status 70. Nested arrays are supported.

A structure declaration introduces a named type before subsequent declarations use it. Fields follow declaration order with natural alignment and trailing padding. A structure can refer to itself through a pointer. Structures cannot contain themselves by value.

Local arrays and structures use `var name: Type;` and start zero-initialized. Zero string fields print as empty strings. A zero pointer field is null. Aggregates are addressable and pass between functions by pointer. Aggregate literals, copies and by-value parameters and returns are unsupported. An object and a function's named local storage are each limited to 1 MiB.
