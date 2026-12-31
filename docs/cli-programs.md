# Command-line programs

<img src="../assets/z-logo.png" alt="Official Z Programming Language logo" width="96">

Run a Z program with `zc run source.z -- argument1 argument2`. This compiles a native executable in a temporary directory, runs it with the current working directory and inherited input and output streams, then removes the files. To keep an executable, use `zc build`.

| Function | Result |
| --- | --- |
| `argc(): usize` | Argument count including index zero |
| `arg(index: usize): str` | Argument bytes. Index zero is the source path under `zc run` and the invocation name in a built executable. An out-of-range index returns an empty string |
| `str_len(value: str): usize` | Number of bytes |
| `str_byte(value: str, index: usize): i32` | Byte 0–255, or -1 for an out-of-range index |
| `write(value: str): void` | Writes bytes to stdout without adding a newline |
| `write_error(value: str): void` | Writes bytes to stderr without adding a newline |
| `read_byte(): i32` | Reads one byte from stdin, returning -1 at EOF or -2 on an I/O error |
| `put_byte(byte: i32): bool` | Writes one byte to stdout. Returns false and writes nothing if the value lies outside 0–255 |
| `open_read(path: str): i32` | Opens a file for reading and returns its descriptor, or -1 on failure. Paths must be nonempty and contain no NUL bytes |
| `read_file_byte(fd: i32): i32` | Reads one byte from the descriptor, using the same result codes as `read_byte` |
| `create_file(path: str): i32` | Creates a new file for writing and returns its descriptor. Returns -1 if the path already exists or creation fails |
| `read_block(fd: i32, buffer: *u8, count: i32): i32` | Reads up to count bytes, returning the number read, 0 at EOF or for a zero count on a valid descriptor, or -1 on error |
| `write_block(fd: i32, buffer: *u8, count: i32): i32` | Attempts to write count bytes, returning the number written or -1 on error |
| `close_file(fd: i32): bool` | Closes a descriptor and reports success |

`print` appends a newline, and `exit` terminates the process. Output failures terminate with status 1 if the Linux syscall reports the failure. The runtime caches argument strings until process exit. Byte I/O issues one transfer per byte. Block I/O can transfer a full buffer in one operation. Both block functions reject negative counts. Pass a buffer with at least count accessible bytes beginning at the supplied pointer. Short transfers can occur, and callers should handle them. The standard library's `copy_stream` handles short writes and leaves both descriptors open.

[copy-file.z](../examples/copy-file.z) copies to a new destination, with errors written to stderr. If an I/O error occurs after creation, a partial destination can remain.

The [hex viewer](../examples/hex.z) formats bytes as lowercase hexadecimal in rows of 16. With no argument it reads stdin. With a path it reads that file.

The [text module](../std/text.z) includes byte-string equality and checked signed decimal conversion. See [inspect.z](../examples/inspect.z) for argument parsing, [copy.z](../examples/copy.z) for standard streams and [count-lines.z](../examples/count-lines.z) for read-only files.
