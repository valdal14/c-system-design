#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>

#define MAX_SYS_MEMORY 2147483648UL
#define MAX_SENSOR_BUCKETS ((MAX_SYS_MEMORY) / (sizeof(struct Sensor)))
#define CALC_SENSOR_BUCKETS(capacity) ((capacity) / sizeof(struct Sensor))

/// MEMORY LAYOUT ------------------------------------------------------

/**
 * @brief Memory Layout for data associated with a plane
 * ID   : The id of the streamed row/id 
 * HOURS: The Flight hours of a given plane 
 */
struct Sensor
{
    struct Sensor *hash_next;
    struct Sensor *next;
    struct Sensor *prev;
    uint32_t id;
    uint32_t flight_hours;
    // 32 bytes Sensor struct 
};

struct SensorTable 
{
    struct Sensor **buffer;
    // 8 bytes SensorTable struct 
};

struct LRUCache
{
    struct SensorTable *table;
    struct Sensor *old;
    struct Sensor *new;
    size_t memory_allocated;
    size_t max_memory;
    size_t sensor_buckets;
    size_t sensors_count;
    // 56 bytes Cache struct 
};


/// API ---------------------------------------------------------------- 

/**
 * @brief Validates the given capacity by checking
 * the capacity has a valid power of 2 value without
 * using the modulo operator to reduce CPU cycles.
 *
 * The validation checks that the given capacity is 
 * greater than 0 and at least the same size of the 
 * Sensor struct
 *
 * @param capacity size_t
 * @return bool true on success false othewise
 */
bool validate(size_t capacity);


/**
 * @brief Inits the LRUCache
 *
 * @param chace LRUCache double pointer
 * @param capacity size_t
 * @return void
 */
void init(struct LRUCache **cache, size_t capacity);

/**
 * @brief Destroys all previous allocated objects
 *
 * @param cache LRUCache struct double pointer 
 * @return void
 */
void destroy(struct LRUCache **cache);

/// TESTING API  -------------------------------------------------------

int main(void)
{
    /// Assert memory footprint ----------------------------------------
    
    assert(sizeof(struct Sensor) == 32);
    assert(sizeof(struct SensorTable) == 8);
    assert(sizeof(struct LRUCache) == 56);
    /// ----------------------------------------------------------------
    
    /// Assert validate function ---------------------------------------

    // success of power of 2 Memory cap 
    bool validation_success = validate(MAX_SYS_MEMORY);
    assert(validation_success == true);
    // failes when capacity is 0 
    bool validation_failed1 = validate(0);
    assert(validation_failed1 == false);
    // failes on power of 2 capacity but less than the size of a Sensor 
    bool validation_failed2 = validate(8);
    assert(validation_failed2 == false);
    // failes on non-power of 2 capacity
    bool validation_failed3 = validate(18);
    assert(validation_failed3 == false);
    // failes on odd or prime capacity
    bool validation_failed4 = validate(3);
    assert(validation_failed4 == false);
    // failes on capacity greater than MAX_SYS_MEMORY (still power of 2)
    bool validation_failed5 = validate(4294967296ULL);
    assert(validation_failed5 == false);
    /// ----------------------------------------------------------------

    /// Assert macro functions -----------------------------------------
    
    // assert CALC_SENSOR_BUCKETS
    size_t bk_s1 = CALC_SENSOR_BUCKETS(32);
    assert(bk_s1 == 1);
    // assert MAX_SENSOR_BUCKETS 
    assert(MAX_SENSOR_BUCKETS == 67108864);
    /// ----------------------------------------------------------------

    /// Assert LRUCache init -------------------------------------------
    
    // assert LRUCache init valid cache 
    struct LRUCache *cache = NULL;
    init(&cache, 128);
    assert(cache != NULL);
    assert(cache->sensor_buckets == 4);
    assert(cache->max_memory == 128);
    assert(cache->memory_allocated == 0); 
    assert(cache->sensors_count == 0); 
    destroy(&cache);
    // assert LRUCache init invalid cache 
    init(NULL, 64);
    assert(cache == NULL);
    // assert passing invalid capacity
    struct LRUCache *bad;
    init(&bad, 50);
    assert(bad == NULL);
    /// ----------------------------------------------------------------


    return 0;
}

/// IMPLEMENTATION -----------------------------------------------------

bool validate(size_t capacity) 
{
    return ((capacity & (capacity - 1)) == 0) && 
        (capacity > 0) && 
        (capacity >= sizeof(struct Sensor) && 
        (capacity <= MAX_SYS_MEMORY)
    );
}


void init(struct LRUCache **cache, size_t capacity) {

    if (cache == NULL) return;
    *cache = NULL;
    
    if (!validate(capacity)) return;
    
    // alloc the LRUCache
    struct LRUCache *new_cache = (struct LRUCache *)calloc(1, sizeof(struct LRUCache));
    if (new_cache == NULL) return;

    // alloc the SensorTable
    new_cache->table = (struct SensorTable *)calloc(1, sizeof(struct SensorTable));
    if (new_cache->table == NULL)
    {
        free(new_cache);
        return;
    }

    size_t sensor_buckets_count = CALC_SENSOR_BUCKETS(capacity);

    // alloc the SensorTable's buffer 
    new_cache->table->buffer = (struct Sensor **)calloc(sensor_buckets_count, sizeof(struct Sensor *));
    if (new_cache->table->buffer == NULL)
    {
        free(new_cache->table);
        free(new_cache);
        return;
    }

    new_cache->old = NULL;
    new_cache->new = NULL;
    new_cache->memory_allocated = 0;
    new_cache->max_memory = capacity;
    new_cache->sensor_buckets = sensor_buckets_count;
    new_cache->sensors_count = 0;
    
    *cache = new_cache;
}

void destroy(struct LRUCache **cache)
{
    if (cache == NULL || *cache == NULL) return;

    struct LRUCache *target = *cache;

    struct Sensor *current = target->old;
    while (current != NULL)
    {
        struct Sensor *next_sensor = current->next;
        free(current);
        current = next_sensor;
    }

    free(target->table->buffer);
    free(target->table);
    free(target);
    *cache = NULL;
}
