func popcount_u64(value: u64): u64 {
    var remaining: u64 = value;
    var count: u64 = 0;
    while remaining != 0 {
        remaining = remaining & (remaining - 1);
        count = count + 1;
    }
    return count;
}

func rotate_left_u64(value: u64, distance: u64): u64 {
    var shift: u64 = distance & 63;
    return (value << shift) | (value >> ((64 - shift) & 63));
}

func rotate_right_u64(value: u64, distance: u64): u64 {
    var shift: u64 = distance & 63;
    return (value >> shift) | (value << ((64 - shift) & 63));
}
