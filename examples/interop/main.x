extern func c_negate(value: i8): i8;
extern func c_add(value: *i32, amount: i32): void;

func main(): i32 {
    var answer: i32 = 40;
    c_add(&answer, 2);
    print(answer);
    print(c_negate(9));
    return 0;
}
