extern func serial_read(): u8;
extern func serial_write(byte: u8): void;

func console_write(text: str): void {
    for i: usize in 0 .. str_len(text) {
        serial_write(str_byte(text, i) as u8);
    }
}

func read_line(line: *[128]u8, skip_lf: *bool): i32 {
    var length: i32 = 0;
    var overflow: bool = false;
    while true {
        var byte: u8 = serial_read();
        if *skip_lf {
            *skip_lf = false;
            if byte == 10 { continue; }
        }
        if byte == 13 || byte == 10 {
            *skip_lf = byte == 13;
            console_write("\r\n");
            if overflow { return -1; }
            return length;
        }
        if overflow { continue; }
        if byte == 8 || byte == 127 {
            if length > 0 {
                length = length - 1;
                serial_write(8);
                serial_write(32);
                serial_write(8);
            }
        } else if byte >= 32 && byte <= 126 {
            if length == 128 {
                overflow = true;
            } else {
                (*line)[length] = byte;
                length = length + 1;
                serial_write(byte);
            }
        }
    }
    return -1;
}

func matches(line: *[128]u8, length: i32, command: str): bool {
    if length as usize != str_len(command) { return false; }
    for i: i32 in 0 .. length {
        if (*line)[i] as i32 != str_byte(command, i as usize) {
            return false;
        }
    }
    return true;
}

func kernel_main(): void {
    var line: [128]u8;
    var skip_lf: bool = false;
    console_write("X boot console\r\n");
    console_write("Type help for commands.\r\n");
    while true {
        console_write("x> ");
        var length: i32 = read_line(&line, &skip_lf);
        if length < 0 {
            console_write("Line too long\r\n");
        } else if length == 0 {
            continue;
        } else if matches(&line, length, "help") {
            console_write("help  version  echo TEXT  clear  halt\r\n");
        } else if matches(&line, length, "version") {
            console_write("X 1.0.0 (x86_64-none)\r\n");
        } else if matches(&line, length, "clear") {
            console_write("\r\n");
            serial_write(27);
            console_write("[2J");
            serial_write(27);
            console_write("[H");
        } else if matches(&line, length, "halt") {
            console_write("System halted\r\n");
            return;
        } else if matches(&line, length, "echo") {
            console_write("\r\n");
        } else if length >= 5 && matches(&line, 5, "echo ") {
            for i: i32 in 5 .. length { serial_write(line[i]); }
            console_write("\r\n");
        } else {
            console_write("Unknown command\r\n");
        }
    }
}
