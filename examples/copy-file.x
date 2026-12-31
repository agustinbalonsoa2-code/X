import "../std/io.x";

func main(): i32 {
    if argc() != 3 {
        write_error("Usage: copy-file SOURCE DESTINATION\n");
        return 2;
    }
    var source: i32 = open_read(arg(1));
    if source < 0 {
        write_error("Could not open source\n");
        return 1;
    }
    var destination: i32 = create_file(arg(2));
    if destination < 0 {
        close_file(source);
        write_error("Could not create destination\n");
        return 1;
    }
    var copied: bool = copy_stream(source, destination);
    var destination_closed: bool = close_file(destination);
    var source_closed: bool = close_file(source);
    if !copied || !destination_closed || !source_closed {
        write_error("Copy failed\n");
        return 1;
    }
    return 0;
}
