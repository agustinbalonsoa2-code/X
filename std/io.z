// Transfer binary data between two open descriptors.
// The caller owns both descriptors and is responsible for closing them.
func copy_stream(source: i32, destination: i32): bool {
    var bytes: [4096]u8;
    var length: i32 = read_block(source, &bytes[0], 4096);
    while length > 0 {
        var offset: i32 = 0;
        while offset < length {
            var written: i32 = write_block(destination, &bytes[offset], length - offset);
            if written <= 0 { return false; }
            offset = offset + written;
        }
        length = read_block(source, &bytes[0], 4096);
    }
    return length == 0;
}
