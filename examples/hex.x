func hex_digit(value: u8): u8 {
    if value < 10 { return value + ('0' as u8); }
    return value - 10 + ('a' as u8);
}

func hex_stream(source: i32): bool {
    var input: [64]u8;
    var output: [192]u8;
    var column: i32 = 0;
    var length: i32 = read_block(source, &input[0], 64);
    while length > 0 {
        var used: i32 = 0;
        for i: i32 in 0 .. length {
            if column != 0 {
                output[used] = ' ' as u8;
                used = used + 1;
            }
            output[used] = hex_digit(input[i] >> 4);
            output[used + 1] = hex_digit(input[i] & 15);
            used = used + 2;
            column = column + 1;
            if column == 16 {
                output[used] = '\n' as u8;
                used = used + 1;
                column = 0;
            }
        }
        var offset: i32 = 0;
        while offset < used {
            var written: i32 = write_block(1, &output[offset], used - offset);
            if written <= 0 { return false; }
            offset = offset + written;
        }
        length = read_block(source, &input[0], 64);
    }
    if length < 0 { return false; }
    if column != 0 { write("\n"); }
    return true;
}

func main(): i32 {
    if argc() > 2 {
        write_error("Usage: hex [FILE]\n");
        return 2;
    }
    var source: i32 = 0;
    if argc() == 2 {
        source = open_read(arg(1));
        if source < 0 {
            write_error("Could not open input\n");
            return 1;
        }
    }
    var ok: bool = hex_stream(source);
    if argc() == 2 && !close_file(source) { ok = false; }
    if !ok {
        write_error("Hex conversion failed\n");
        return 1;
    }
    return 0;
}
