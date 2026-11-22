#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>
#include <stddef.h>

#define SLOTS_CAPACITY 4

typedef struct Drone
{
    struct Drone *next;
    uint16_t key;
    uint16_t value;
    // 12 + 4 paddings 
} Drone;

/**
 * @brief Allocates and initializes a new Drone node on the heap.
 *
 * @param key uint16_t: Unique identifier for the drone.
 * @param value uint16_t: Associated payload value.
 * @return Drone*: Pointer to the allocated Drone, or NULL if malloc fails.
 */
Drone *create_drone(uint16_t key, uint16_t value);

/**
 * @brief Hash function using power of two
 * approach to return the index based on 
 * key and size without using the expensive
 * % operator
 *
 * @param key uint16_t: Unique identifier for the drone.
 * @param size size_t: Number of buckets (power of two)
 * @return size_t: The index 
 */
size_t hash(uint16_t key, size_t size);

/**
 * @brief Adds a new node to the Drone buffer 
 *
 * @param buffer Drone pointer
 * @param buffer_size size_t
 * @param drone Drone pointer
 * @return void
 */
void add(Drone *buffer[], size_t buffer_size, Drone *drone);

/**
 * @brief Releases all allocated drones
 *
 * @param buffer Drone pointer
 * @param buffer_size size_t
 * @return void 
 */
void release(Drone *buffer[], size_t buffer_size);

int main(void)
{
    Drone *slots[SLOTS_CAPACITY] = {0};

    // Creates the node pointers 
    Drone *n1 = create_drone(1, 100);
    Drone *n2 = create_drone(5, 500);
    Drone *n3 = create_drone(2, 200);
    
    // add drones 
    add(slots, SLOTS_CAPACITY, n1);
    add(slots, SLOTS_CAPACITY, n2);
    add(slots, SLOTS_CAPACITY, n3);

    // assert insertion
    assert(slots[0] == NULL);
    assert(slots[3] == NULL);
    assert(slots[1]->value == 100);
    assert(slots[1]->next == n2);
    assert(slots[1]->next->value == 500);
    assert(slots[1]->next->next == NULL);
    assert(slots[2] != NULL);
    assert(slots[2]->key == 2);
    assert(slots[2]->value == 200);
    assert(slots[2]->next == NULL);

    // stack vs heap
    // &slots[1] (type: Drone **) is the STACK address where the slot itself lives.
    printf("STACK - address of slot slots[1]:       %p\n", (void *)&slots[1]);

    // slots[1] (type: Drone *) is the value stored inside that slot:
    // the HEAP address of n1 returned by malloc.
    printf("HEAP  - address of n1 (slots[1]):       %p\n", (void *)slots[1]);

    // slots[1]->next (type: Drone *) follows n1 and reads its 'next' pointer:
    // the HEAP address of n2 returned by the second malloc.
    // (Adding '&' here would print the address of n1's first field, which equals slots[1].)
    printf("HEAP  - address of n2 (slots[1]->next): %p\n", (void *)slots[1]->next);

    // release
    release(slots, SLOTS_CAPACITY);

    // assert release
    assert(slots[0] == NULL);
    assert(slots[1] == NULL);
    assert(slots[2] == NULL);
    assert(slots[3] == NULL);

    return 0;
}

Drone *create_drone(uint16_t key, uint16_t value) {

    Drone *d = (Drone *)malloc(sizeof(Drone));
    if (d == NULL) return NULL;

    d->key = key;
    d->value = value;
    d->next = NULL;

    return d;
}

size_t hash(uint16_t key, size_t size) {
    return key & (size - 1);
}

void add(Drone *buffer[], size_t buffer_size, Drone *drone) {
    
    if (buffer == NULL || drone == NULL) exit(EXIT_FAILURE);

    size_t idx = hash(drone->key, buffer_size);
    
    if (buffer[idx] == NULL)
    {
        buffer[idx] = drone;
    }
    else
    {
        Drone *d = buffer[idx];
        while (d->next != NULL) d = d->next;
        
        d->next = drone;
    }
}

void release(Drone *buffer[], size_t buffer_size) {
   
    if (buffer == NULL) return;

    for (size_t i = 0; i < buffer_size; i++)
    {
        Drone *d = buffer[i];
        
        while (d != NULL)
        {
            Drone *next_node = d->next;
            free(d);
            d = next_node;
        }

        buffer[i] = NULL;
    }
}
