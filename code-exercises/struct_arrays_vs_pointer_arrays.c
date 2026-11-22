#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <stddef.h>

typedef struct Drone
{
    struct Drone *next;
    uint16_t key;
    uint16_t value;
    // 12 + 4 paddings 
} Drone;

int main(void)
{
    Drone values[4] = {0};
    Drone *pointers[4] = {0};
    assert(sizeof(values) == 64); // 16 (size of the Drone struct) x = 64 
    assert(sizeof(pointers) == 32); // 8 (size of a pointer) x 4 = 32 
    printf("sizeof values = %zu\n", sizeof(values));
    printf("sizeof pointers = %zu\n", sizeof(pointers));
    // measuring the stride by subtracting the pointers
    ptrdiff_t values_stride = (char *)&values[1] - (char *)&values[0];
    printf("values_stride: %td\n", values_stride);
    assert(values_stride == 16);

    ptrdiff_t pointers_stride = (char *)&pointers[1] - (char *)&pointers[0];
    printf("pointers_stride: %td\n", pointers_stride);
    assert(pointers_stride == 8);

    // Asserting the NULL pointers 
    assert(pointers[0] == NULL);

    Drone d = { .next = NULL, .key = 10, .value = 100 };
    values[2] = d;
    d.value = 999;
    // stores at index 2 the pointer to the Drone d 
    pointers[2] = &d;
    assert(d.value == 999);
    assert(pointers[2]->value == 999);
    // addresses
    printf("Address of instance 'd': %p\n", (void *)&d);
    printf("Address of &values[2]: %p\n", (void *)&values[2]);
    printf("Address of &pointers[2]: %p\n", (void *)&pointers[2]);
    printf("Address of pointers[2]: %p\n", (void *)pointers[2]);
    
    return 0;
}
