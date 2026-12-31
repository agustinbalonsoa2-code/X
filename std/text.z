func text_equal(left: str, right: str): bool {
    var length: usize = str_len(left);
    if length != str_len(right) { return false; }
    var i: usize = 0;
    while i < length {
        if str_byte(left, i) != str_byte(right, i) { return false; }
        i = i + 1;
    }
    return true;
}

func parse_i32(text: str, result: *i32): bool {
    var length: usize = str_len(text);
    var i: usize = 0;
    var negative: bool = str_byte(text, 0) == 45;
    if negative || str_byte(text, 0) == 43 { i = 1; }
    if i == length { return false; }
    var last_digit_limit: i32 = 7;
    if negative { last_digit_limit = 8; }
    var magnitude: i32 = 0;
    while i < length {
        var digit: i32 = str_byte(text, i) - 48;
        if digit < 0 || digit > 9 { return false; }
        if magnitude < -214748364 ||
           (magnitude == -214748364 && digit > last_digit_limit) {
            return false;
        }
        magnitude = magnitude * 10 - digit;
        i = i + 1;
    }
    if negative { *result = magnitude; }
    else { *result = -magnitude; }
    return true;
}
