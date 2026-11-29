#include <stdio.h>

int compute_series(int a, int b)
{
    int base;
    int total = 0;

    if (a > b) {
        base = a - b;
    } else {
        base = b - a;
    }

    for (int i = 1; i <= 4; i++) {
        total += base + i;
    }

    return total;
}

int main(void)
{
    int res = compute_series(12, 5);
    printf("Result: %d\n", res);
    return 0;
}
