# Compiler architecture

<img src="../assets/z-logo.png" alt="Official Z Programming Language logo" width="96">

The C17 driver in `src/main.c` runs one compilation per process. The shared declarations in `include/z.h` define the boundaries between stages.

1. The module loader resolves canonical file paths and tracks import traversal. The source reader retains each file for diagnostics. Each token carries its source and starting offset. Errors print a code, location, source line and caret.
2. The scanner in `src/lexer` skips comments and whitespace, identifies lexemes and decodes escapes. The tokenizer links successive tokens and adds an end marker.
3. The recursive-descent parser uses precedence climbing for expressions. It constructs the AST with the node allocator in `src/ast`. Arena storage lasts until process exit.
4. Semantic analysis registers top-level declarations before checking function bodies. A symbol stack implements lexical scope. The type checker propagates integer expectations, validates calls and checks returns. The typed AST records resolved declarations and local slots. This is the stopping point for `check`.
5. The optional optimizer folds constant integer and boolean expressions after type checking. Lowering emits a linear sequence of typed instructions per function. Slot numbers represent parameters, locals and reusable temporaries. A frame records the high-water mark. Short-circuit operations use conditional jumps. Calls evaluate arguments into consecutive slots. The IR dump is a debugging format.
6. The x86-64 emitter selects NASM instructions. Scalars occupy eight-byte stack slots. Aggregates use aligned storage, and loads and stores through addresses use the scalar width. Sign or zero extension after arithmetic preserves narrower widths. Strings reside in read-only data with a 64-bit byte length followed by bytes. The string value is the address of the length field.
7. The driver invokes NASM for an ELF64 relocatable object and GNU LD for a static executable with a non-executable stack. It uses argument vectors and temporary files, then renames completed outputs. Tool failures propagate to the CLI.

## Calls and targets

The System V AMD64 integer calling convention uses RDI, RSI, RDX, RCX, R8 and R9, then stack arguments pushed in reverse order. The caller aligns RSP to 16 bytes before a call. RBP anchors the frame and is restored on return. Results use RAX. All Z arguments are currently single-word values. Z function labels use a `z_` prefix. This internal representation does not define a public foreign ABI.

The build embeds the separate Linux runtime source into the compiler. Its entry point calls `z_main`. The runtime uses Linux syscalls for file and console I/O, argument storage and process termination. A future freestanding target will need its own entry, output and termination hooks.

A future object writer can consume the same IR, sharing instruction selection after separating it from NASM formatting. It will need section layout, symbols, instruction encoding and relocations. Foreign calls will require external symbols, layout rules, ABI tests and language-specific wrappers where needed.
