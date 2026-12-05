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
 * DAYS : The days the plane has been operational  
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

struct Cache
{
    struct SensorTable *table;
    struct Sensor *old;
    struct Sensor *new;
    size_t max_memory;
    size_t memory_allocated;
    size_t max_sensors;
    size_t sensors_count;
    // 48 bytes Cache struct 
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
 * @paran capacity size_t
 * @return bool true on success false othewise
 */
bool validate(size_t capacity);


/// TESTING API  -------------------------------------------------------

int main(void)
{
    /// Assert memory footprint ----------------------------------------
    
    assert(sizeof(struct Sensor) == 32);
    assert(sizeof(struct SensorTable) == 8);
    assert(sizeof(struct Cache) == 56);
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
