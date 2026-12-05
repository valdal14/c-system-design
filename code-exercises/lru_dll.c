#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>

#define LRU_MAX_SYS_MEMORY ((size_t)1 << 31)
#define LRU_MAX_SENSOR_BUCKETS ((LRU_MAX_SYS_MEMORY) / (sizeof(struct Sensor)))
#define LRU_CALC_SENSOR_BUCKETS(capacity) ((capacity) / sizeof(struct Sensor))

/**
 * @brief Represents the return status of LRUCache operations.
 */
enum LRUStatus
{
    LRU_OK = 0,
    LRU_ERR_NULL_CACHE,
    LRU_ERR_INVALID_CAPACITY,
    LRU_ERR_CACHE_ALLOC_FAIL,
    LRU_ERR_SENSOR_BUFFER_ALLOC_FAIL
};

/// MEMORY LAYOUT ******************************************************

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
static_assert(sizeof(struct Sensor) == 32, "Sensor must be 32 bytes");

/**
 * @brief Memory layout for the LRUCache
 */
struct LRUCache
{
    struct Sensor **buffer;
    struct Sensor *oldest; // head 
    struct Sensor *newest; // tail
    size_t memory_allocated;
    size_t max_memory;
    size_t sensor_buckets;
    size_t sensors_count;
    // 56 bytes Cache struct 
};
static_assert(sizeof(struct LRUCache) == 56, "LRUCache must be 56 bytes");


/// API ****************************************************************

/**
 * @brief Validates that a requested cache memory capacity is within bounds
 *        and a strict power of two without using the modulo operator.
 *
 * Checks that @p capacity is at least @c sizeof(struct Sensor), at most
 * @c LRU_MAX_SYS_MEMORY, and a power of two.
 *
 * @param capacity Requested maximum sensor payload capacity in bytes.
 * @return true if @p capacity is valid; false otherwise.
 */
static bool validate(size_t capacity);

/**
 * @brief Allocates and initializes an LRUCache instance.
 *
 * Unconditionally sets @c *cache to @c NULL before validating @p capacity.
 * Callers must not pass a pointer to an already-allocated cache without
 * destroying it first. On success, the caller owns @c *cache and must release
 * it via lru_destroy().
 *
 * @param[out] cache    Double pointer receiving the allocated LRUCache handle.
 * @param[in]  capacity Maximum sensor memory capacity in bytes (power of two,
 *                      within [sizeof(struct Sensor), LRU_MAX_SYS_MEMORY]).
 * @return LRU_OK on success; LRU_ERR_NULL_CACHE if @p cache is NULL;
 *         LRU_ERR_INVALID_CAPACITY if @p capacity fails validation;
 *         LRU_ERR_CACHE_ALLOC_FAIL or LRU_ERR_SENSOR_BUFFER_ALLOC_FAIL on OOM.
 */
enum LRUStatus lru_init(struct LRUCache **cache, size_t capacity);

/**
 * @brief Frees all sensors, the hash bucket buffer, and the LRUCache struct,
 *        then sets @c *cache to @c NULL.
 *
 * Safe to call with @c NULL or an already-destroyed cache handle (idempotent).
 *
 * @param[in,out] cache Double pointer to the LRUCache to destroy.
 * @return void
 */
void lru_destroy(struct LRUCache **cache);

/// TESTING API  *******************************************************

static void assert_validate_routine(void)
{
    // success of power of 2 Memory cap 
    bool validation_success1 = validate(LRU_MAX_SYS_MEMORY);
    assert(validation_success1 == true);
    bool validation_success2 = validate(32);
    assert(validation_success2 == true);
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
    // failes In-range non-powers of 2
    bool validation_failed6 = validate(48);
    assert(validation_failed6 == false);
    // assert the the upper boundary
    bool validation_failed7 = validate(LRU_MAX_SYS_MEMORY - 1);
    assert(validation_failed7 == false);
}

static void assert_macros(void)
{
    // assert LRU_CALC_SENSOR_BUCKETS
    size_t bk_s1 = LRU_CALC_SENSOR_BUCKETS(32);
    assert(bk_s1 == 1);
    size_t bk_s2 = LRU_CALC_SENSOR_BUCKETS(32 + 32);
    assert(bk_s2 == 2);
    // assert LRU
    assert(LRU_MAX_SENSOR_BUCKETS == 67108864);
}

static void assert_cache_alloc(void)
{
    struct LRUCache *cache = NULL;
    // assert init and destory methods on success 
    enum LRUStatus status = lru_init(&cache, 128);
    assert(status == LRU_OK);
    assert(cache != NULL);
    assert(cache->buffer != NULL);
    assert(cache->oldest == NULL);
    assert(cache->newest == NULL);
    assert(cache->sensor_buckets == 4);
    assert(cache->max_memory == 128);
    assert(cache->memory_allocated == 0);
    assert(cache->sensors_count == 0);

    lru_destroy(&cache);
    assert(cache == NULL);
    lru_destroy(&cache); // idempotent double-destroy
    lru_destroy(NULL);   // NULL double-pointer guard

    // assert init failures 
    enum LRUStatus err_state1 = lru_init(NULL, 64);
    assert(err_state1 == LRU_ERR_NULL_CACHE);

    struct LRUCache *bad;
    enum LRUStatus err_state2 = lru_init(&bad, 50); 
    assert(err_state2 == LRU_ERR_INVALID_CAPACITY);
    assert(bad == NULL);
}

/// MAIN METHOD  *******************************************************

int main(void)
{
    // Executing tests 
    assert_validate_routine();
    assert_macros();
    assert_cache_alloc();
    
    return 0;
}

/// IMPLEMENTATION -----------------------------------------------------

static bool validate(size_t capacity)
{
    return (capacity >= sizeof(struct Sensor)) &&
           (capacity <= LRU_MAX_SYS_MEMORY) &&
           ((capacity & (capacity - 1)) == 0);
}

enum LRUStatus lru_init(struct LRUCache **cache, size_t capacity)
{
    if (cache == NULL) return LRU_ERR_NULL_CACHE;
    *cache = NULL;
    
    if (!validate(capacity)) return LRU_ERR_INVALID_CAPACITY;
    
    // alloc the LRUCache
    struct LRUCache *new_cache = calloc(1, sizeof(*new_cache));
    if (new_cache == NULL) return LRU_ERR_CACHE_ALLOC_FAIL;

    size_t sensor_buckets_count = LRU_CALC_SENSOR_BUCKETS(capacity);

    // alloc the Sensor's buffer (double pointer)
    new_cache->buffer = calloc(sensor_buckets_count, sizeof(*new_cache->buffer));
    if (new_cache->buffer == NULL)
    {
        free(new_cache);
        return LRU_ERR_SENSOR_BUFFER_ALLOC_FAIL;
    }

    new_cache->oldest = NULL;
    new_cache->newest = NULL;
    new_cache->memory_allocated = 0;
    new_cache->max_memory = capacity;
    new_cache->sensor_buckets = sensor_buckets_count;
    new_cache->sensors_count = 0;
    
    *cache = new_cache;
    return LRU_OK;
}


void lru_destroy(struct LRUCache **cache)
{
    if (cache == NULL || *cache == NULL) return;

    struct LRUCache *target = *cache;

    struct Sensor *current = target->oldest;
    while (current != NULL)
    {
        struct Sensor *next_sensor = current->next;
        free(current);
        current = next_sensor;
    }

    free(target->buffer);
    free(target);
    *cache = NULL;
}
