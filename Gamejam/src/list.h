/*
* TODO: license block
*/

#ifndef LIST_H
#define LIST_H

#include <assert.h>             // Required for: assert()
#include <stdlib.h>             // Required for: size_t, NULL

#define LIST_MIN_CAPACITY 16

// Dynamic array list data structure (aka vector)
typedef struct List {
    void *items;
    size_t len;
    size_t capacity;
    const size_t elemSize;
} List;

// Array list creation
List CreateList(size_t elemSize);                                               // Create an array list with default capacity
List CreateListFromData(size_t elemSize, const void *data, size_t size);        // Create an array list and copy specied data
void DestroyList(List *list);                                                   // Destroy an array list

// Element management
void ListAppend(List *list, const void *elem);                                  // Append an element to the end of array list
void ListInsert(List *list, const void *elem, size_t pos);                      // Insert an element at pos of array list
void ListRemove(List *list, size_t pos);                                        // Remove an element from pos of array list
void ListResize(List *list, size_t size);                                       // Resize array list to n entries

// Convenience macros
#define DefineList(T, Name)                                                                                                                             \
    typedef struct Name                                                         { T *items; size_t len; size_t capacity; size_t elemSize; } Name;       \
    typedef struct Name##Iterator                                               { size_t i; T *val; } Name##Iterator;                                   \
    typedef struct Name##ConstIterator                                          { size_t i; const T *val; } Name##ConstIterator;                        \
                                                                                                                                                        \
    static inline Name Create##Name()                                           { List list = CreateList(sizeof(T));                                    \
                                                                                    return *(Name *)&list; }                                            \
    static inline Name Create##Name##FromData(const void *data, size_t size)    { List list = CreateListFromData(sizeof(T), data, size);                \
                                                                                    return *(Name *)&list; }                                            \
    static inline void Destroy##Name(Name *list)                                { DestroyList((List *)list); }                                          \
                                                                                                                                                        \
    static inline void Name##Append(Name *list, const T elem)                   { return ListAppend((List *)list, &elem); }                             \
    static inline void Name##AppendPtr(Name *list, const T *elem)               { return ListAppend((List *)list, elem); }                              \
    static inline void Name##Insert(Name *list, const T elem, size_t pos)       { return ListInsert((List *)list, &elem, pos); }                        \
    static inline void Name##InsertPtr(Name *list, const T *elem, size_t pos)   { return ListInsert((List *)list, elem, pos); }                         \
    static inline void Name##Pop(Name *list, size_t n)                          { assert(n <= list->len); list->len -= n; }                             \
    static inline void Name##Remove(Name *list, size_t pos)                     { ListRemove((List *)list, pos); }                                      \
    static inline void Name##Resize(Name *list, size_t size)                    { ListResize((List *)list, size); }                                     \
                                                                                                                                                        \
    static inline T Name##Get(Name *list, size_t pos)                           { if (pos >= list->len) return (T){ 0 }; return list->items[pos]; }     \
    static inline T *Name##GetPtr(Name *list, size_t pos)                       { if (pos >= list->len) return NULL; return &list->items[pos]; }        \

#define foreach(Iterator, it, list) \
    for (Iterator it = { .i = 0, .val = &list.items[0] }; it.i < list.len; it.val = &list.items[++it.i])

// Define popular array list types
DefineList(int, IntList)
DefineList(float, FloatList)

#endif // LIST_H

