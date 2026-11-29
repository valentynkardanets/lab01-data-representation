#include <stdio.h>
#include <stdint.h>
#include <ctype.h>

void print_binary_8(uint8_t value)
{
    for (int i = 7; i >= 0; i--) {
        printf("%u", (value >> i) & 1u);
    }
}

const char *detect_endianness(void)
{
    uint32_t test = 0x01020304;
    unsigned char *p = (unsigned char *)&test;

    if (p[0] == 0x04) {
        return "Little-endian";
    } else if (p[0] == 0x01) {
        return "Big-endian";
    }
    return "Unknown";
}

void inspect_byte(uint8_t value)
{
    printf("\nDecimal:      %u\n", value);
    printf("Hexadecimal:  0x%02X\n", value);
    printf("Binary:       ");
    print_binary_8(value);
    printf("\n");

    if (isprint(value)) {
        printf("Character:    %c\n", value);
    } else {
        printf("Character:    (non-printable)\n");
    }
}

void inspect_uint32(uint32_t value)
{
    unsigned char *p = (unsigned char *)&value;

    printf("\nValue: 0x%08X\n\n", value);
    printf("Size: %zu bytes\n\n", sizeof(value));
    printf("Memory:\n");

    for (size_t i = 0; i < sizeof(value); i++) {
        printf("byte %zu: 0x%02X\n", i, p[i]);
    }

    printf("\nByte order: %s\n", detect_endianness());
}

int main(void)
{
    unsigned int byte_input = 0;

    printf("Enter value (0-255): ");
    if (scanf("%u", &byte_input) != 1 || byte_input > 255) {
        printf("Invalid input. Please enter a number between 0 and 255.\n");
        return 1;
    }
    inspect_byte((uint8_t)byte_input);

    uint32_t val32 = 0;
    printf("\nEnter 32-bit hex value (e.g., 0x12345678): ");
    if (scanf("%x", &val32) != 1) {
        printf("Invalid hex input.\n");
        return 1;
    }
    inspect_uint32(val32);

    return 0;
}
