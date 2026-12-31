struct Sample {
    readings: [3]i16;
}

func update(value: *i16, reading: i16): void {
    *value = reading;
}

func main(): i32 {
    var sample: Sample;
    update(&sample.readings[1], 42);
    print(sample.readings[1]);
    return 0;
}
