#include <stdio.h>
#include <stdint.h>

void print_binary(uint8_t value)
{
    for (int i = 7; i >= 0; i--) {
        printf("%u", (value >> i) & 1u);
    }
}

int main(void)
{
    int8_t signed_value = -1;
    uint8_t unsigned_value = 255;

    printf("signed_value   (int8_t):  Decimal = %d,   Hex = 0x%02X, Binary = ",
           signed_value, (uint8_t)signed_value);
    print_binary((uint8_t)signed_value);
    printf("\n");

    printf("unsigned_value (uint8_t): Decimal = %u, Hex = 0x%02X, Binary = ",
           unsigned_value, unsigned_value);
    print_binary(unsigned_value);
    printf("\n");

    return 0;
}
