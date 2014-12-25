#ifndef DATA_ABSTRACT_H
#define DATA_ABSTRACT_H

#include <stdlib.h>

/***** Linked List Declarations *****/

// Define structure for linked list elements
typedef struct llist_element_t {
    void *data;
    struct llist_element_t *next;
} llist_element_t;

// Define structure for linked lists
typedef struct llist_t {
    size_t size;
    int (*match)(const void *key1, const void *key2);
    void (*dtor)(void *self);       // Destructor for linked list elements
    llist_element_t *head;
    llist_element_t *tail;
    unsigned int ref_count;
} llist_t;

// Public interface

llist_t *llist_create(void (*dtor)(void *data));

llist_t *llist_incref(llist_t *list);

void llist_decref(llist_t *list);

int llist_ins_next(llist_t *list, llist_element_t *element, const void *data);

int llist_rem_next(llist_t *list, llist_element_t *element, void **data);

int llist_del_next(llist_t *list, llist_element_t *element);

#define llist_size(list) ( (list)->size )

#define llist_head(list) ( (list)->head )

#define llist_tail(list) ( (list)->tail )

#define llist_is_head(list, element) ( (element) == (list)->head ? 1 : 0 )

#define llist_is_tail(element) ( (element)->next == NULL ? 1 : 0 )

#define llist_data(element) ( (element)->data )

#define llist_next(element) ( (element)->next )

int llist_mergesort(llist_t *list, int (*compare)(const void *key1, const void *key2));

/* Returns 0 upon success & -1 upon error;
   For an ascendoing sort, the compare() function should return 1 if key1 > key2, 0 if key1 == key2, and -1 if key1 < key2; a passed value of NULL must be treated as the highest possible value, i.e., compare(NULL, key2) must return 1, compare(key1, NULL) must return -1,  and compare(NULL, NULL) should return 0.
   For a descending sort, all comparison logic is reversed, and now NULL should be treated as the lowest possible value (the above comparisons involving NULL must still evaluate the same).
 */



/***** Hash Table Declarations *****/




#endif
