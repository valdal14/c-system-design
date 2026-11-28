#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define KEY_SHIFT 0x00
#define TEM_SHIFT 0x08
#define HUM_SHIFT 0x10
#define VIS_SHIFT 0x18
#define PRU_SHIFT 0x20
#define UVI_SHIFT 0x28
#define FEL_SHIFT 0x30
#define PRE_SHIFT 0x38

#define KEY_MASK  (0xFFULL << KEY_SHIFT)
#define TEM_MASK  (0xFFULL << TEM_SHIFT)
#define HUM_MASK  (0xFFULL << HUM_SHIFT)
#define VIS_MASK  (0xFFULL << VIS_SHIFT)
#define PRU_MASK  (0xFFULL << PRU_SHIFT)
#define UVI_MASK  (0xFFULL << UVI_SHIFT)
#define FEL_MASK  (0xFFULL << FEL_SHIFT)
#define PRE_MASK  (0xFFULL << PRE_SHIFT)

/**
 * @brief The Packet kvp representation (16 bytes, zero padding on 64-bit).
 * - bits [0-7]   -> id (key)
 * - bits [8-15]  -> temperature
 * - bits [16-23] -> humidity
 * - bits [24-31] -> visibility in km
 * - bits [32-39] -> pressure
 * - bits [40-47] -> uv index
 * - bits [48-55] -> feels like
 * - bits [56-63] -> precipitation
 */
typedef struct Packet
{
    struct Packet *next;
    uint64_t kvp;
} Packet;

/**
 * @brief Fixed-capacity hash table storing bit-packed weather packets (24 bytes).
 */
typedef struct
{
    struct Packet **buffer;
    size_t max_buffer_capacity;
    size_t packet_count;
} PacketTable;

/**
 * @brief Packs eight 8-bit weather fields into a single 64-bit integer.
 *
 * @param id uint8_t: Packet identifier stored in byte 0.
 * @param temp uint8_t: Temperature stored in byte 1.
 * @param humidity uint8_t: Humidity stored in byte 2.
 * @param visibility uint8_t: Visibility in km stored in byte 3.
 * @param pressure uint8_t: Pressure stored in byte 4.
 * @param uv uint8_t: UV index stored in byte 5.
 * @param feelslike uint8_t: Feels-like temperature stored in byte 6.
 * @param precipitation uint8_t: Precipitation stored in byte 7.
 * @return uint64_t: Bit-packed 64-bit value.
 */
static uint64_t pack_kvp(uint8_t id,
                         uint8_t temp,
                         uint8_t humidity,
                         uint8_t visibility,
                         uint8_t pressure,
                         uint8_t uv,
                         uint8_t feelslike,
                         uint8_t precipitation);

/**
 * @brief Generates a bucket index from a key using a bitmask for power-of-two bucket counts.
 *
 * @param key uint32_t: Lookup key to hash.
 * @param bucket_count size_t: Number of slots in the bucket array (must be a power of two).
 * @return size_t: Bucket index in the range [0, bucket_count - 1].
 */
size_t hash(uint32_t key, size_t bucket_count);

/**
 * @brief Checks whether a given size is a non-zero power of two.
 *
 * @param capacity size_t: Value to validate.
 * @return bool: true if capacity is a power of two, false otherwise.
 */
bool ivc(size_t capacity);

/**
 * @brief Allocates and initializes a PacketTable with a power-of-two byte budget.
 *
 * @param table PacketTable**: Output pointer set to the initialized table, or NULL on failure.
 * @param capacity size_t: Hard byte cap for stored packets (power of two, >= sizeof(Packet)).
 * @return void
 */
void init(PacketTable **table, size_t capacity);

/**
 * @brief Inserts a new Packet or updates an existing Packet with the same id in place.
 *
 * @param table PacketTable*: Target hash table.
 * @param id uint8_t: Packet identifier (key).
 * @param temp uint8_t: Temperature value.
 * @param humidity uint8_t: Humidity value.
 * @param visibility uint8_t: Visibility in km.
 * @param pressure uint8_t: Pressure value.
 * @param uv uint8_t: UV index value.
 * @param feelslike uint8_t: Feels-like temperature value.
 * @param precipitation uint8_t: Precipitation value.
 * @return bool: true on successful insert or update, false if table is NULL, cap is reached, or allocation fails.
 */
bool store(PacketTable *table,
           uint8_t id,
           uint8_t temp,
           uint8_t humidity,
           uint8_t visibility,
           uint8_t pressure,
           uint8_t uv,
           uint8_t feelslike,
           uint8_t precipitation);

/**
 * @brief Looks up a stored Packet by its 8-bit identifier.
 *
 * @param table PacketTable*: Target hash table.
 * @param id uint8_t: Identifier (key) of the packet to retrieve.
 * @return Packet*: Pointer to the matching Packet, or NULL if not found.
 */
Packet *find(PacketTable *table, uint8_t id);

/**
 * @brief Unpacks and prints all weather metrics from a Packet to stdout.
 *
 * @param p const Packet*: Pointer to the Packet to display.
 * @return void
 */
void read_packet(const Packet *p);

/**
 * @brief Releases all Packet nodes, the bucket array, and the PacketTable itself.
 *
 * @param table PacketTable*: Pointer to the table to destroy (safe no-op if NULL).
 * @return void
 */
void clean(PacketTable *table);

/// MAIN - TESTING -----------------------------------------------------------------------

int main(void)
{
    assert(sizeof(Packet) == 16);
    assert(sizeof(PacketTable) == 24);

    PacketTable *table = NULL;
    init(&table, 256); // 16 buckets, hard cap of 16 packets (256 bytes)
    assert(table != NULL);

    // 1. Insert zero-key, 3-way collision in bucket 1 (1, 17, 33), and bucket 4 (20)
    assert(store(table, 0,  10, 40, 20, 2, 1, 10, 0) == true);
    assert(store(table, 1,  14, 45, 10, 3, 3, 12, 0) == true);
    assert(store(table, 17, 22, 70, 17, 3, 4, 19, 1) == true);
    assert(store(table, 33, 25, 65, 18, 4, 5, 24, 0) == true);
    assert(store(table, 20, 16, 46, 15, 3, 4, 15, 0) == true);
    assert(table->packet_count == 5);

    // 2. Update head (1), middle (17), and tail (33) in place — zero leaks, count unchanged
    assert(store(table, 1,  17, 50, 12, 3, 3, 15, 0) == true);
    assert(store(table, 17, 28, 72, 16, 3, 6, 27, 2) == true);
    assert(store(table, 33, 30, 60, 20, 5, 7, 29, 0) == true);
    assert(table->packet_count == 5);

    Packet *p17 = find(table, 17);
    assert(p17 != NULL);
    assert(((p17->kvp & TEM_MASK) >> TEM_SHIFT) == 28);

    // 3. Fill remaining 11 slots to hit the exact 16-packet (256-byte) ceiling
    for (uint8_t id = 100; id < 111; id++)
    {
        assert(store(table, id, 20, 50, 10, 3, 2, 20, 0) == true);
    }
    assert(table->packet_count == 16);

    // 4. Reject 17th new packet cleanly, but still allow updating an existing packet while full
    assert(store(table, 200, 10, 10, 10, 1, 1, 10, 0) == false);
    assert(find(table, 200) == NULL);
    assert(table->packet_count == 16);

    assert(store(table, 17, 31, 75, 14, 4, 8, 30, 3) == true);
    assert(table->packet_count == 16);

    Packet *updated = find(table, 17);
    assert(updated != NULL);
    assert(((updated->kvp & TEM_MASK) >> TEM_SHIFT) == 31);
    read_packet(updated);

    // 5. Full teardown
    clean(table);
    table = NULL;
    clean(NULL);

    return 0;
}

/// IMPLEMENTATION -----------------------------------------------------------------------

static uint64_t pack_kvp(uint8_t id,
                         uint8_t temp,
                         uint8_t humidity,
                         uint8_t visibility,
                         uint8_t pressure,
                         uint8_t uv,
                         uint8_t feelslike,
                         uint8_t precipitation)
{
    uint64_t kvp = 0;
    kvp |= ((uint64_t)id            & 0xFFULL) << KEY_SHIFT;
    kvp |= ((uint64_t)temp          & 0xFFULL) << TEM_SHIFT;
    kvp |= ((uint64_t)humidity      & 0xFFULL) << HUM_SHIFT;
    kvp |= ((uint64_t)visibility    & 0xFFULL) << VIS_SHIFT;
    kvp |= ((uint64_t)pressure      & 0xFFULL) << PRU_SHIFT;
    kvp |= ((uint64_t)uv            & 0xFFULL) << UVI_SHIFT;
    kvp |= ((uint64_t)feelslike     & 0xFFULL) << FEL_SHIFT;
    kvp |= ((uint64_t)precipitation & 0xFFULL) << PRE_SHIFT;
    return kvp;
}

bool ivc(size_t capacity)
{
    return (capacity != 0) && ((capacity & (capacity - 1)) == 0);
}

size_t hash(uint32_t key, size_t bucket_count)
{
    return key & (bucket_count - 1);
}

void init(PacketTable **table, size_t capacity)
{
    if (table == NULL) return;
    *table = NULL;

    if (!ivc(capacity) || capacity < sizeof(Packet)) return;

    PacketTable *ht = calloc(1, sizeof(PacketTable));
    if (ht == NULL) return;

    size_t buckets = capacity / sizeof(Packet);
    ht->buffer = calloc(buckets, sizeof(Packet *));
    if (ht->buffer == NULL)
    {
        free(ht);
        return;
    }

    ht->max_buffer_capacity = capacity;
    ht->packet_count = 0;
    *table = ht;
}

bool store(PacketTable *table,
           uint8_t id,
           uint8_t temp,
           uint8_t humidity,
           uint8_t visibility,
           uint8_t pressure,
           uint8_t uv,
           uint8_t feelslike,
           uint8_t precipitation)
{
    if (table == NULL) return false;

    size_t buckets = table->max_buffer_capacity / sizeof(Packet);
    size_t idx = hash(id, buckets);

    // Walk the entire collision chain first to check for an existing key
    Packet *current = table->buffer[idx];
    Packet *tail = NULL;

    while (current != NULL)
    {
        uint8_t packet_id = (uint8_t)((current->kvp & KEY_MASK) >> KEY_SHIFT);
        if (packet_id == id)
        {
            current->kvp = pack_kvp(id, temp, humidity, visibility,
                                    pressure, uv, feelslike, precipitation);
            return true;
        }
        tail = current;
        current = current->next;
    }

    // Enforce hard byte ceiling before allocating
    if ((table->packet_count + 1) * sizeof(Packet) > table->max_buffer_capacity)
    {
        return false;
    }

    // Allocate and link into empty bucket or tail of collision chain
    Packet *p = calloc(1, sizeof(Packet));
    if (p == NULL) return false;

    p->next = NULL;
    p->kvp = pack_kvp(id, temp, humidity, visibility,
                      pressure, uv, feelslike, precipitation);

    if (tail == NULL)
    {
        table->buffer[idx] = p;
    }
    else
    {
        tail->next = p;
    }

    table->packet_count += 1;
    return true;
}

Packet *find(PacketTable *table, uint8_t id)
{
    if (table == NULL) return NULL;

    size_t idx = hash(id, table->max_buffer_capacity / sizeof(Packet));
    Packet *current = table->buffer[idx];

    while (current != NULL)
    {
        uint8_t packet_id = (uint8_t)((current->kvp & KEY_MASK) >> KEY_SHIFT);
        if (packet_id == id) return current;
        current = current->next;
    }

    return NULL;
}

void read_packet(const Packet *p)
{
    if (p == NULL)
    {
        fprintf(stderr, "The given packet was NULL\n");
        return;
    }

    uint8_t id            = (uint8_t)((p->kvp & KEY_MASK) >> KEY_SHIFT);
    uint8_t temp          = (uint8_t)((p->kvp & TEM_MASK) >> TEM_SHIFT);
    uint8_t humidity      = (uint8_t)((p->kvp & HUM_MASK) >> HUM_SHIFT);
    uint8_t visibility    = (uint8_t)((p->kvp & VIS_MASK) >> VIS_SHIFT);
    uint8_t pressure      = (uint8_t)((p->kvp & PRU_MASK) >> PRU_SHIFT);
    uint8_t uv            = (uint8_t)((p->kvp & UVI_MASK) >> UVI_SHIFT);
    uint8_t feelslike     = (uint8_t)((p->kvp & FEL_MASK) >> FEL_SHIFT);
    uint8_t precipitation = (uint8_t)((p->kvp & PRE_MASK) >> PRE_SHIFT);

    printf("-- Weather Reading (ID %u):\n", id);
    printf("\tCurrent Temperature : %u\n", temp);
    printf("\tFeels Like (Temp)   : %u\n", feelslike);
    printf("\tCurrent Visibility  : %u\n", visibility);
    printf("\tCurrent Pressure    : %u\n", pressure);
    printf("\tPrecipitation       : %u\n", precipitation);
    printf("\tHumidity Level      : %u\n", humidity);
    printf("\tCurrent UV-Index    : %u\n", uv);
}

void clean(PacketTable *table)
{
    if (table == NULL) return;

    size_t buckets = table->max_buffer_capacity / sizeof(Packet);
    for (size_t i = 0; i < buckets; i++)
    {
        Packet *p = table->buffer[i];
        while (p != NULL)
        {
            Packet *next_packet = p->next;
            free(p);
            p = next_packet;
        }
    }

    free(table->buffer);
    free(table);
}
