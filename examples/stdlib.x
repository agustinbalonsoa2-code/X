import "../std/integers.x";
import "../std/bits.x";

func main(): i32 {
    print(clamp_i32(120, 0, 100));
    print(gcd_u64(84, 30));
    print(popcount_u64(255));
    print(rotate_right_u64(1, 1));
    return 0;
}
