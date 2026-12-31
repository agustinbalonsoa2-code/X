extern func console_put(byte: char): void;

func log_message(text: str): void {
    for i: usize in 0 .. str_len(text) {
        console_put(str_byte(text, i) as char);
    }
}

func module_init(): bool {
    log_message("X kernel module initialized.\n");
    return true;
}
