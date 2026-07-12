#include "list.h"

#include <assert.h>             // Required for: assert()
#include <stdlib.h>             // Required for: size_t, NULL, malloc(), realloc(), free()
#include <string.h>             // Required for: memcpy(), memmove()


//
// Helper functions
//

static inline size_t SizeToCapacity(size_t size)
{
    size_t capacity = 1;
    for (size_t s = size != 0 ? size - 1 : 0; s != 0; s >>= 1) capacity <<= 1;
    return capacity > LIST_MIN_CAPACITY ? capacity : LIST_MIN_CAPACITY;
}

static inline void CheckGrowth(List *list)
{
    if (list->len == list->capacity)
    {
        size_t oldCapacity = list->capacity;
        list->capacity *= 2;
        list->items = realloc(list->items, list->capacity * list->elemSize);
        memset(list->items + oldCapacity * list->elemSize, 0, (list->capacity - oldCapacity) * list->elemSize);
    }
}


//
// Array list creation
//

// Create an array list with default capacity
List CreateList(size_t elemSize)
{
    size_t size = LIST_MIN_CAPACITY * elemSize;
    return (List){
        .items = memset(malloc(size), 0, size),
        .len = 0,
        .capacity = LIST_MIN_CAPACITY,
        .elemSize = elemSize
    };
}

// Create an array list and copy specied data
List CreateListFromData(size_t elemSize, const void *data, size_t size)
{
    size_t capacity = SizeToCapacity(size);
    void *ptr = malloc(capacity * elemSize);
    memset(ptr, 0, capacity * elemSize);
    if (data != NULL) memcpy(ptr, data, size * elemSize);
    return (List){
        .items = ptr,
        .len = size,
        .capacity = capacity,
        .elemSize = elemSize
    };
}

// Destroy an array list
void DestroyList(List *list)
{
    if (list != NULL) if (list->items != NULL)
        free(list->items);
}

//
// Element management
//

// Append an element to the end of array list
void ListAppend(List *list, const void *elem)
{
    CheckGrowth(list);
    memcpy((char *)list->items + list->len++ * list->elemSize, elem, list->elemSize);
}

// Insert an element at pos of array list
void ListInsert(List *list, const void *elem, size_t pos)
{
    assert(pos <= list->len);
    CheckGrowth(list);
    memmove((char *)list->items + (pos + 1) * list->elemSize, (char *)list->items + pos * list->elemSize, (list->len++ - pos) * list->elemSize);
    memcpy((char *)list->items + pos * list->elemSize, elem, list->elemSize);
}

// Remove an element from pos of array list
void ListRemove(List *list, size_t pos)
{
    assert(pos < list->len);
    memmove((char *)list->items + pos * list->elemSize, (char *)list->items + (pos + 1) * list->elemSize, (--list->len - pos) * list->elemSize);
}

// Resize array list to n entries
void ListResize(List *list, size_t size)
{
    if (size > list->capacity)
    {
        size_t oldCapacity = list->capacity;
        list->capacity = SizeToCapacity(size);
        list->items = realloc(list->items, list->capacity * list->elemSize);
        memset(list->items + oldCapacity * list->elemSize, 0, (list->capacity - oldCapacity) * list->elemSize);
    }
    list->len = size;
}

