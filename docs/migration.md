# Migrating from Z 1.0.0 to X 1.0.0

X continues the Z codebase under a new name. The documented language behavior, optimizations, Linux runtime, standard library interfaces and experimental targets are carried forward.

| Z 1.0.0 | X 1.0.0 |
| --- | --- |
| `zc build main.z -o main` | `xc build main.x -o main` |
| `zc check main.z` | `xc check main.x` |
| `file.z` | `file.x` |
| `error[Z0001]` | `error[X0001]` |
| `z-console.img` | `x-console.img` |

## Temporary source and command compatibility

`xc` accepts both `.x` and legacy `.z` sources. Rename application sources and update their import paths when convenient. An import that names a `.z` file uses that exact file when it exists. If it is missing, the compiler tries the same path with an `.x` extension. This allows legacy projects to use the renamed standard library. Imports naming `.x` retain exact-path behavior.

For existing scripts, `make compat` creates the opt-in alias `build/compat/zc`. It invokes the same `xc` binary, reports the X identity and is available if you explicitly use that path or put its directory on PATH. Standard installation and release archives provide `xc`. No removal date has been set for the transition.

For project tooling, prefer `X_SAN_CC` and `X_TARNIX_SRC`. The earlier `SAN_CC` and `TARNIX_SRC` settings still work as fallbacks. `CC` and `QEMU` remain tool settings.

## Rebuilding native objects

Existing standalone executables can continue to run. When relinking, rebuild all compiler-generated objects and extract a matching runtime with `xc runtime`. The new compiler emits `x_` function symbols and `__xrt_` runtime symbols. Experimental Tarnix modules export `x_module_<name>`. Update startup stubs and other glue that reference these generated symbols. An external C name that collides with a generated function name needs a distinct linker symbol. Noncolliding C symbols with the `x_` prefix still work. The System V AMD64 calling convention and the tested Tarnix ABI 1 descriptor layout are preserved.

## Release history

[Z 1.0.0](https://github.com/agustinbalonsoa2-code/X/releases/tag/v1.0.0) is the original Z stable release. Its Git tag and artifacts remain historical. The X release tag is `x-v1.0.0`, leaving `v1.0.0` attached to the Z release.

## GitHub repository

The original repository was renamed to [agustinbalonsoa2-code/X](https://github.com/agustinbalonsoa2-code/X) in place. Existing checkouts can update their origin.

```sh
git remote set-url origin https://github.com/agustinbalonsoa2-code/X.git
```

The previous Z release tags and assets remain available. X 1.0.0 uses the distinct tag `x-v1.0.0`.
