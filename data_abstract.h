#ifndef DATA_ABSTRACT_H
#define DATA_ABSTRACT_H

#include <stdlib.h>

/***** Singly Linked List Declarations *****/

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
    size_t ref_count;
} llist_t;

// Public Interface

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


/***** Doubly-Linked List Declarations *****/

// Define a structure for doubly-linked list elements
typedef struct dllist_element_t {
	void *data;
	struct dllist_element_t *prev;
	struct dllist_element_t *next;
} dllist_element_t;

// Define a structure for doubly-linked lists
typedef struct dllist_t {
	size_t size;
	int (*match)(const void *key1, const void *key2);
	void (*dtor)(void *self);       // Destructor for linked list elements
	dllist_element_t *head;
	dllist_element_t *tail;
	size_t ref_count;
} dllist_t;

// Public Interface

dllist_t *dllist_create(void (*dtor)(void *data));

dllist_t *dllist_incref(dllist_t *list);

void dllist_decref(dllist_t *list);

int dllist_ins_next(dllist_t *list, dllist_element_t *element, const void *data);

int dllist_ins_prev(dllist_t *list, dllist_element_t *element, const void *data);

int dllist_remove(dllist_t *list, dllist_element_t *element, void **data);

int dllist_delete(dllist_t *list, dllist_element_t *element);

#define dllist_size(list) ( (list)->size )

#define dllist_head(list) ( (list)->head )

#define dllist_tail(list) ( (list)->tail )

#define dllist_is_head(element) ( (element)->prev == NULL ? 1 : 0 )

#define dllist_is_tail(element) ( (element)->next == NULL ? 1 : 0 )

#define dllist_data(element) ( (element)->data )

#define dllist_prev(element) ( (element)->prev )

#define dllist_next(element) ( (element)->next )


/***** Circular Linked List Declarations *****/

// Define a structure for circular linked list elements
typedef struct cllist_element_t {
	void *data;
	struct cllist_element_t *next;
} cllist_element_t;

// Define a structure for circular linked lists
typedef struct cllist_t {
	size_t size;
	int (*match)(const void *key1, const void *key2);
	void (*dtor)(void *self);       // Destructor for linked list elements
	cllist_element_t *tail;
	size_t ref_count;
} cllist_t;

// Public Interface

cllist_t *cllist_create(void (*dtor)(void *data));

cllist_t *cllist_incref(cllist_t *list);

void cllist_decref(cllist_t *list);

int cllist_ins_next(cllist_t *list, cllist_element_t *element, const void *data);

int cllist_rem_next(cllist_t *list, cllist_element_t *element, void **data);

int cllist_del_next(cllist_t *list, cllist_element_t *element);

#define cllist_size(list) ( (list)->size )

cllist_element_t *cllist_head(cllist_t *list);

#define cllist_tail(list) ( (list)->tail )

#define cllist_data(element) ( (element)->data )

#define cllist_next(element) ( (element)->next )


/***** Circular Doubly-Linked List Declarations *****/

// Define a structure for circular doubly-linked list elements
typedef struct cdllist_element_t {
	void *data;
	struct cdllist_element_t *prev;
	struct cdllist_element_t *next;
} cdllist_element_t;

// Define a structure for circular doubly-linked lists
typedef struct cdllist_t {
	size_t size;
	int (*match)(const void *key1, const void *key2);
	void (*dtor)(void *self);       // Destructor for linked list elements
	cdllist_element_t *head;
	size_t ref_count;
} cdllist_t;

// Public Interface

cdllist_t *cdllist_create(void (*dtor)(void *data));

cdllist_t *cdllist_incref(cdllist_t *list);

void cdllist_decref(cdllist_t *list);

int cdllist_ins_next(cdllist_t *list, cdllist_element_t *element, const void *data);

int cdllist_ins_prev(cdllist_t *list, cdllist_element_t *element, const void *data);

int cdllist_remove(cdllist_t *list, cdllist_element_t *element, void **data);

int cdllist_delete(cdllist_t *list, cdllist_element_t *element);

#define cdllist_size(list) ( (list)->size )

#define cdllist_head(list) ( (list)->head )

cdllist_element_t *cdllist_tail(cdllist_t *list);

#define cdllist_data(element) ( (element)->data )

#define cdllist_prev(element) ( (element)->prev )

#define cdllist_next(element) ( (element)->next )







#endif
