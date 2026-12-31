func main(): i32 {
    if argc() != 2 {
        print("Usage: count-lines FILE");
        return 2;
    }
    var file: i32 = open_read(arg(1));
    if file < 0 {
        print("Unable to open file");
        return 1;
    }
    var lines: usize = 0;
    while true {
        var byte: i32 = read_file_byte(file);
        if byte == -1 { break; }
        if byte == -2 {
            close_file(file);
            print("Unable to read file");
            return 1;
        }
        if byte != 10 { continue; }
        lines = lines + 1;
    }
    if !close_file(file) { return 1; }
    print(lines);
    return 0;
}
