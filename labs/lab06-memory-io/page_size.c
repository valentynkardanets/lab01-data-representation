#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("Page size: %ld bytes\n", sysconf(_SC_PAGESIZE));
    return 0;
}
