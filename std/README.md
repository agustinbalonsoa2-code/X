# Standard library

Import these modules by relative path. For example, programs in `examples/` can use `import "../std/integers.x";`. Public function names share the program namespace.

| Module | Function | Behavior |
| --- | --- | --- |
| integers.x | min_i32, max_i32 | Return the smaller or larger input |
| integers.x | clamp_i32 | Constrain the value between the two inclusive endpoints in either order |
| integers.x | gcd_u64 | Compute the greatest common divisor, with zero for two zero inputs |
| bits.x | popcount_u64 | Count set bits |
| bits.x | rotate_left_u64, rotate_right_u64 | Rotate by the distance modulo 64 |
| text.x | text_equal | Compare complete byte strings, including embedded zero bytes |
| text.x | parse_i32 | Parse a signed decimal integer, returning false on malformed input or overflow. Updates the output only on success |
| io.x | copy_stream | Copy binary blocks between descriptors and report success. The caller closes both descriptors |

`print` and `exit` are compiler built-ins backed by the Linux runtime. They require no import.
