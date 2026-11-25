#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <assert.h>

#define MAX_INIT_BYTES 1024
#define MAX_BUFFER_BYTES 2048
#define MAX_ALLOC_BYTES (MAX_BUFFER_BYTES + sizeof(HashTable))

typedef struct Drone
{
    struct Drone *next;
    uint16_t key;
    uint16_t value;
    uint8_t is_occupied;
} Drone;

typedef struct
{
    uint16_t len;
    uint16_t capacity;
    uint32_t allocated_bytes;
    struct Drone buffer[];
} HashTable;

/**
 * @brief Checks if the given size if a power of two
 * 
 * @param size size_t: The size of the hash table 
 * @return uint8_t: 1 if its a power of 2 or 0 if
 * it not.
 */
uint8_t is_potts(size_t size);

/**
 * @brief Helper hash function that generates and index
 * based on the given key (uint16_t) and size (size_t)
 *
 * @param key uint16_t
 * @param size size_t
 * @return size_t as the generated index 
 */
size_t hash(uint16_t key, size_t size);

/**
 * @brief Inits the HashTable struct
 *
 * @param size size_t
 * @return HashTable pointer
 */
HashTable *init(size_t size);

/**
 * @brief Adds a new drone element in the buffer 
 *
 * @param table HashTable pointer
 * @param key uint16_t 
 * @param value uint16_t
 * @return uint8_t: Returns 1 for success insert 0 otherwise
 */
uint8_t add(HashTable *table, uint16_t key, uint16_t value);

int main(void)
{
    HashTable *ht = init(MAX_INIT_BYTES);
    printf("HashTable and buffer allocated at address %p\n", (void *)ht);
    // Add values 
    uint8_t a1 = add(ht, 0x3333, 14);
    assert(a1 == 1);
    uint8_t a2 = add(ht, 0x3333, 14);
    assert(a2 == 1);

    return 0;
}

/// IMPLEMENTATION ------------------------------------------------------------------------------

uint8_t is_potts(size_t size) {
    return ((size != 0) && ((size & (size - 1))) == 0) ? 1 : 0;
}

size_t hash(uint16_t key, size_t size) {
    assert(is_potts(size) == 1);
    return key & (size - 1);
}

HashTable *init(size_t size) {
    
    assert(size <= MAX_INIT_BYTES && size >= sizeof(Drone) && is_potts(size) == 1);
    
    uint16_t buckets = size / sizeof(Drone);
    assert(is_potts(buckets) == 1); 

    size_t initial_bytes = (sizeof(Drone) * buckets) + sizeof(HashTable);

    HashTable *table = (HashTable *)calloc(1, initial_bytes);

    if (table == NULL) 
    {
        fprintf(stderr, "Could not allocated the memory for the HashTable\n");
        exit(EXIT_FAILURE);
    }
    
    table->len = 0;
    table->capacity = buckets;
    table->allocated_bytes = initial_bytes;
    return table;
}

uint8_t add(HashTable *table, uint16_t key, uint16_t value) {
    
    if (table == NULL || key == 0 || value == 0) return 0;

    if ((table->len * sizeof(Drone)) > MAX_BUFFER_BYTES)
    {
        // Let's evaluate if resizing or LRU 
        fprintf(stderr, "Reached max capacity\n");
        return 0;
    }

    Drone *drone = (Drone *)((char *)table->buffer + (table->len * sizeof(Drone)));
    if (drone == NULL) return 0;
    
    size_t idx = hash(key, table->capacity);

    drone->key = key;
    drone->value = value;

    Drone *slot = &table->buffer[idx];

    if (slot->is_occupied == 0)
    {
        printf("Empty Index\n");
        drone->next = NULL;
        table->buffer[idx] = *drone;
    }
    else
    {
        while (slot->next != NULL) slot = slot->next;
        printf("Current key: %hu", slot->key);
        assert(slot->next == NULL);
    }

    table->len += 1;

    return 1;

}
