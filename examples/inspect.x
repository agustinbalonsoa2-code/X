import "../std/text.x";

func main(): i32 {
    if argc() != 2 {
        print("Usage: inspect NUMBER");
        return 2;
    }
    var input: str = arg(1);
    var number: i32 = 0;
    if !parse_i32(input, &number) {
        print("Expected a signed 32-bit decimal integer");
        return 2;
    }
    write("Parsed: ");
    print(number);
    return 0;
}
