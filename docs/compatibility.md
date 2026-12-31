# X 1.x compatibility

X 1.0.0 continues the stable Z 1.0.0 language and Linux x86-64 toolchain under the X identity. See the [migration guide](migration.md) for command, extension and symbol changes. Supported source programs should keep compiling across 1.x updates with the documented behavior. Bug fixes may correct behavior that contradicts the specification. A change that intentionally breaks the documented source or CLI contract requires a new major release.

## Covered by the 1.x policy

- The grammar, type rules, evaluation order and arithmetic defined in the language specification.
- Documented Linux runtime functions and standard library interfaces.
- The documented Linux commands and flags for checking, building, running and emitting objects. Existing status codes retain their meaning.
- Calling fixed-arity C functions from X through the documented scalar types and the Linux System V AMD64 convention.

Recompile X sources when upgrading the toolchain. The compatibility policy covers source behavior. The internal X symbol layout, object byte layout, IR dump, NASM listing, diagnostic wording and optimizer output may change. Pointer dereferences outside a live object and calls with mismatched foreign signatures are outside the language contract.

## Experimental targets

The x86_64-none and x86_64-tarnix targets, the BIOS serial console and the Tarnix module ABI integration are experimental. Their interfaces can change in 1.x. The verified Tarnix integration uses linked-in modules with Tarnix OS 0.6.179 and its ABI 1 registry.

See the [language specification](language.md), [command-line guide](cli-programs.md) and [Tarnix integration guide](tarnix-modules.md).
