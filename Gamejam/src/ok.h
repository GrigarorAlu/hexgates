/*
* TODO: license block
*/

#ifndef ARRAYLIST_H
#define ARRAYLIST_H

#include <stdlib.h>             // Required for: size_t

#define ARRAYLIST_MIN_CAPACITY 16

// Dynamic array list data structure (aka vector)
typedef struct ArrayList {
    void *data;
    size_t elemSize;
    size_t size;
    size_t capacity;
} ArrayList;

// Array list creation
ArrayList CreateArrayList(size_t elemSize);                                     // Create an array list with default capacity
ArrayList CreateArrayListFromData(size_t elemSize, void *data, size_t size);    // Create an array list and copy specied data

// Element management
void ArrayListAppend(ArrayList *list, void *elem);                             // Append an element to the end of array list
void ArrayListInsert(ArrayList *list, void *elem, size_t pos);                 // Insert an element at pos of array list
void ArrayListRemove(ArrayList *list, size_t pos);                              // Remove an element from pos of array list

// Convenience macros
#define ArrayListHelper(T, Name)                                                                                                \
    inline ArrayList Create##Name() { return CreateArrayList(sizeof(T)); }                                                      \
    inline ArrayList Create##Name##FromData(void *data, size_t size) { return CreateArrayListFromData(sizeof(T), data, size); } \
                                                                                                                                \
    inline void Name##Append(ArrayList *list, T elem) { return ArrayListAppend(list, &elem); }                                  \
    inline void Name##AppendPtr(ArrayList *list, T *elem) { return ArrayListAppend(list, elem); }                               \
    inline void Name##Insert(ArrayList *list, T elem, size_t pos) { return ArrayListInsert(list, &elem, pos); }                 \
    inline void Name##InsertPtr(ArrayList *list, T *elem, size_t pos) { return ArrayListInsert(list, elem, pos); }              \
    inline void Name##Remove(ArrayList *list, size_t pos) { return ArrayListRemove(list, pos); }                                \
                                                                                                                                \
    inline T Name##Get(ArrayList *list, size_t pos) { return ((T *)list->data)[pos]; }                                          \
    inline T *Name##GetPtr(ArrayList *list, size_t pos) { return &((T *)list->data)[pos]; }                                     \

// Define popular arrar list types
ArrayListHelper(int, IntList)
ArrayListHelper(float, FloatList)

#endif // ARRAYLIST_H

