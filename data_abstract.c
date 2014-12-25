#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "data_abstract.h"

llist_t *llist_create(void (*dtor)(void *data)) {
    // Allocate memory for the new linked list
    llist_t *list = malloc(sizeof(llist_t));
    if (list == NULL) {
        return NULL;
    }
    
    // Initialize the list
    list->size = 0;
    list->match = NULL;
    list->dtor = dtor;
    list->head = NULL;
    list->tail = NULL;
    list->ref_count = 1;
    
    return list;
}

static void llist_destroy(llist_t *list) {
    void *data;
    
    // Remove each element
    while (llist_size(list) > 0) {
        if (llist_rem_next(list, NULL, (void **) &data) == 0 && list->dtor != NULL) {
            // Call the destructor for the data
            list->dtor(data);
        }
    }
    
    // Deallocate memory for linked list
    free(list);
}

llist_t *llist_incref(llist_t *list) {
    list->ref_count++;
    return list;
}

void llist_decref(llist_t *list) {
    assert(list->ref_count > 0);
    if (--list->ref_count == 0) {
        llist_destroy(list);
    }
}

int llist_ins_next(llist_t *list, llist_element_t *element, const void *data) {
    llist_element_t *new_element;
    
    // Allocate stroage for the new element
    if ((new_element = malloc(sizeof(llist_element_t))) == NULL) {
        return -1;
    }
    
    // Insert the element into the list
    
    new_element->data = (void *) data;
    
    if (element == NULL) {
        // Handle insertion at the head of the list
        if (llist_size(list) == 0) {
            list->tail = new_element;
        }
        
        new_element->next = list->head;
        list->head = new_element;
    } else {
        // Handle insertion somewhere other than at the head
        if (element->next == NULL) {
            list->tail = new_element;
        }
        
        new_element->next = element->next;
        element->next = new_element;
    }
    
    // Adjust the size of the list to account for the inserted element
    list->size++;
    
    return 0;
}

int llist_rem_next(llist_t *list, llist_element_t *element, void **data) {
    llist_element_t *old_element;
    
    // Do not allow removal from an empty list
    if (llist_size(list) == 0) {
        return -1;
    }
    
    // Remove the element from the list
    if (element == NULL) {
        // Handle removal from the head of the list
        *data = list->head->data;
        old_element = list->head;
        list->head = list->head->next;
        
        if (llist_size(list) == 1) {
            list->tail = NULL;
        }
    } else {
        // Handle removal from somewhere other than the head
        if (element->next == NULL) {
            return -1;
        }
        
        *data = element->next->data;
        old_element = element->next;
        element->next = element->next->next;
        
        if (element->next == NULL) {
            list->tail = element;
        }
    }
    
    // Free the storage allocated by the abstract datatype
    free(old_element);
    
    // Adjust the size of the list to account for the removed element
    list->size--;
    
    return 0;
}

int llist_del_next(llist_t *list, llist_element_t *element) {
    void *data;
    
    if(llist_rem_next(list, element, &data) != 0) {
        return -1;
    }
    
    list->dtor(data);
    
    return 0;
}

int llist_mergesort(llist_t *list, int (*compare)(const void *key1, const void *key2)) {
    // Check that list and compare are not NULL
    if (list == NULL || compare == NULL) {
        return -1;
    }
    
    // Check to see if the list has a size of 1 or less, return if it does
    if (llist_size(list) < 2) {
        return 0;
    }
    
    // Create list objects for the split list halves
    llist_t *split1 = llist_create(list->dtor);
    llist_t *split2 = llist_create(list->dtor);
    
    // Get the final size for each new half
    size_t size1 = llist_size(list) / 2;
    size_t size2 = llist_size(list) - size1;
    
    // Split the list into two halves
    for (size_t i = 0; i < size1; i++) {
        void *data = NULL;
        llist_rem_next(list, NULL, &data);
        llist_ins_next(split1, split1->tail, data);
    }
    for (size_t i = 0; i < size2; i++) {
        void *data = NULL;
        llist_rem_next(list, NULL, &data);
        llist_ins_next(split2, split2->tail, data);
    }
    
    // Sort the split lists
    if (llist_mergesort(split1, compare) == -1 || llist_mergesort(split2, compare) == -1) {
        llist_decref(split1);
        llist_decref(split2);
        return -1;
    }
    
    // Merge the sorted sublists into list; the while loop ends only when both spit1->head & split2->head are both NULL
    while (!(split1->head == NULL && split2->head == NULL)) {
        void *pulled_data = NULL;
        void *data1 = NULL;
        void *data2 = NULL;
        
        // Get the data pointers for the head of each split, or NULL if the head pointer is NULL
        if (split1->head != NULL) {
            data1 = split1->head->data;
        }
        if (split2->head != NULL) {
            data2 = split2->head->data;
        }
        
        // Pull the lowest value off the top of either split (ascending order case)
        int result = compare(data1, data2);
        if (result < 0) {
            llist_rem_next(split1, NULL, &pulled_data);
        } else if (result > 0) {
            llist_rem_next(split2, NULL, &pulled_data);
        } else {
            if (data1 != NULL && data2 != NULL) {
                llist_rem_next(split1, NULL, &pulled_data);
            } else {
                // Unless the user supplied compare function behaves incorrectly, it should be impossible that the following statement is untrue
                assert(data1 == NULL && data2 == NULL);
                // pulled_data will still be NULL after this assertion
            }
        }
        
        // If data is not NULL, insert it at the end of list
        if (pulled_data != NULL) {
            llist_ins_next(list, list->tail, pulled_data);
        }
    }
    
    // Cleanup
    llist_decref(split1);
    llist_decref(split2);
    
    return 0;
}






