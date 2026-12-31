func min_i32(a: i32, b: i32): i32 {
    if a < b { return a; }
    return b;
}

func max_i32(a: i32, b: i32): i32 {
    if a > b { return a; }
    return b;
}

func clamp_i32(value: i32, a: i32, b: i32): i32 {
    var lower: i32 = min_i32(a, b);
    var upper: i32 = max_i32(a, b);
    return min_i32(max_i32(value, lower), upper);
}

func gcd_u64(a: u64, b: u64): u64 {
    var x: u64 = a;
    var y: u64 = b;
    while y != 0 {
        var remainder: u64 = x % y;
        x = y;
        y = remainder;
    }
    return x;
}
