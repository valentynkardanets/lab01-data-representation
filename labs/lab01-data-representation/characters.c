#include <stdio.h>

int main(void)
{
    char chars[] = {'A', 'B', 'a', '0', '9'};
    size_t count = sizeof(chars) / sizeof(chars[0]);

    printf("%-10s %-10s %-10s\n", "Character", "Decimal", "Hex");
    printf("------------------------------\n");

    for (size_t i = 0; i < count; i++) {
        printf("%-10c %-10d 0x%02X\n", chars[i], (unsigned char)chars[i], (unsigned char)chars[i]);
    }

    return 0;
}
