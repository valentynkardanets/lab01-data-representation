#include <stdio.h>
#include <stdint.h>

int main(void)
{
    uint32_t value = 0x12345678;
    unsigned char *p = (unsigned char *)&value;

    printf("value = 0x%08X\n\n", value);
    printf("%-18s %-8s %-6s\n", "Address", "Byte", "Value");
    printf("----------------------------------\n");

    for (size_t i = 0; i < sizeof(value); i++) {
        printf("%-18p byte %-3zu 0x%02X\n", (void *)&p[i], i, p[i]);
    }

    return 0;
}
