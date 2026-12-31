#include <stdint.h>

int8_t c_negate(int8_t value) { return (int8_t)-value; }

void c_add(int32_t *value, int32_t amount) { *value += amount; }
