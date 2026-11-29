#include <stdio.h>

int main(void)
{
    unsigned int values[] = {10, 65, 127, 255, 256, 1024};
    size_t count = sizeof(values) / sizeof(values[0]);

    printf("%-10s %-12s\n", "Decimal", "Hexadecimal");
    printf("----------------------\n");

    for (size_t i = 0; i < count; i++) {
        printf("%-10u 0x%-10X\n", values[i], values[i]);
    }

    return 0;
}
