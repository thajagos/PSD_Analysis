#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "data_abstract.h"

/***** Singly Linked List Definitions *****/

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

static void llist_dtor(llist_t *list) {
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
        llist_dtor(list);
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


/***** Doubly-Linked List Definitions *****/

dllist_t *dllist_create(void (*dtor)(void *data)) {
	
	// Allocate storage for the new doubly-linked list
	dllist_t *list = malloc(sizeof(dllist_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->size = 0;
	list->dtor = dtor;
	list->head = NULL;
	list->tail = NULL;
	list->ref_count = 1;
	
	return list;
}

static void dllist_dtor(dllist_t *list) {
	
	void *data;
	
	// Remove each element
	while (dllist_size(list) > 0) {
		if (dllist_remove(list, dllist_tail(list), (void **) &data) == 0 && list->dtor != NULL) {
			// Call the destructor for the data
			list->dtor(data);
		}
	}
	
	// Deallocate memory for list
	free(list);
}

dllist_t *dllist_incref(dllist_t *list) {
	
	// If list is not NULL, increment its ref_count
	if (list != NULL) {
		list->ref_count++;
	}
	
	return list;
}

void dllist_decref(dllist_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement its ref_count and destroy list if ref_count == 0
	if (--list->ref_count == 0) {
		dllist_dtor(list);
	}
}

int dllist_ins_next(dllist_t *list, dllist_element_t *element, const void *data) {
	
	dllist_element_t *new_element;
	
	// Allocate storage for the new element
	if ((new_element = malloc(sizeof(dllist_element_t))) == NULL) {
		return -1;
	}
	
	// Insert the new element into the list
	new_element->data = (void *) data;
	if (list->size == 0) {
		// Handle insertion when the list is empty
		new_element->prev = NULL;
		new_element->next = NULL;
		list->head = new_element;
		list->tail = new_element;
		
	} else if (element == NULL) {
		// Handle insertion at the head of the list
		new_element->prev = NULL;
		new_element->next = list->head;
		list->head->prev = new_element;
		list->head = new_element;
		
	} else {
		// Handle insertion in the rest of the list
		new_element->prev = element;
		new_element->next = element->next;		
		
		if (element->next == NULL) {
			list->tail = new_element;
		} else {
			element->next->prev = new_element;
		}
		
		element->next = new_element;
	}
	
	// Adjust the size of the list to account for the inserted element
	list->size++;
	
	return 0;
}

int dllist_ins_prev(dllist_t *list, dllist_element_t *element, const void *data) {
	
	dllist_element_t *new_element;
	
	// Allocate storage for the new element
	if ((new_element = malloc(sizeof(dllist_element_t))) == NULL) {
		return -1;
	}
	
	// Insert the new element into the list
	new_element->data = (void *) data;
	if (list->size == 0) {
		// Handle insertion when the list is empty
		new_element->prev = NULL;
		new_element->next = NULL;
		list->head = new_element;
		list->tail = new_element;
		
	} else if (element == NULL) {
		// Handle insertion at the tail of the list
		new_element->prev = list->tail;
		new_element->next = NULL;
		list->tail->next = new_element;
		list->tail = new_element;
		
	} else {
		// Handle insertion in the rest of the list
		new_element->next = element;
		new_element->prev = element->prev;
		
		if (element->prev == NULL) {
			list->head = new_element;
		} else {
			element->prev->next = new_element;
		}
		
		element->prev = new_element;
	}
	
	// Adjust the size of the list to account for the new element
	list->size++;
	
	return 0;
}

int dllist_remove(dllist_t *list, dllist_element_t *element, void **data) {
	
	// Do not allow removal from an empty list
	if (list->size == 0) {
		return -1;
	}
	
	if (element == NULL) {
		// Removal should happen at the head of the list
		element = list->head;
	}
	
	// Remove the element from the list
	*data = element->data;
	if (element == list->head) {
		// Handle removal from the head of the list
		list->head = element->next;
		
		if (list->head == NULL) {
			list->tail = NULL;
		} else {
			element->next->prev = NULL;
		}
		
	} else {
		// Handle removal from other than the head of the list
		element->prev->next = element->next;
		
		if (element->next == NULL) {
			list->tail = element->prev;
		} else {
			element->next->prev = element->prev;
		}
	}
	
	// Free the storage allocated by the abstract datatype
	free(element);
	
	// Adjust the size of the list to account for the removed element
	list->size--;
	
	return 0;
}

int dllist_delete(dllist_t *list, dllist_element_t *element) {
	
	void *data;
	
	if (dllist_remove(list, element, &data) != 0) {
		return -1;
	}
	
	list->dtor(data);
	
	return 0;
}


/***** Circular Linked List Definitions *****/

cllist_t *cllist_create(void (*dtor)(void *data)) {
	
	// Allocate storage for the new circular linked list
	cllist_t *list = malloc(sizeof(cllist_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->size = 0;
	list->match = NULL;
	list->dtor = dtor;
	list->tail = NULL;
	list->ref_count = 1;
	
	return list;
}

static void cllist_dtor(cllist_t *list) {
	
	void *data;
	
	// Remove each element
	while (cllist_size(list) > 0) {
		if(cllist_rem_next(list, cllist_head(list), (void **) &data) == 0 && list->dtor != NULL) {
			// Call the destructor for the data
			list->dtor(data);
		}
	}
	
	// Deallocate memory for list
	free(list);
}

cllist_t *cllist_incref(cllist_t *list) {
	
	// If list is not NULL, increment its ref_count
	if (list != NULL) {
		list->ref_count++;
	}
	
	return list;
}

void cllist_decref(cllist_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement its ref_count and destroy list if ref_count == 0
	if (--list->ref_count == 0) {
		cllist_dtor(list);
	}
}

cllist_element_t *cllist_head(cllist_t *list) {
	
	if (list->tail == NULL) {
		return NULL;
	} else {
		return list->tail->next;
	}
}

int cllist_ins_next(cllist_t *list, cllist_element_t *element, const void *data) {
	
	cllist_element_t *new_element;
	
	// Allocate storage for the new element
	if ((new_element = malloc(sizeof(cllist_element_t))) == NULL) {
		return -1;
	}
	
	// Insert the element into the list
	new_element->data = (void *) data;
	if (cllist_size(list) == 0) {
		// Handle insertion when the list is empty
		new_element->next = new_element;
		list->tail = new_element;
		
	} else if (element == NULL) {
		// Handle insertion at the head of the list
		new_element->next = cllist_head(list);
		list->tail->next = new_element;
		
	} else {
		// Handle insertion in the rest of the list
		if (list->tail == element) {
			list->tail = new_element;
		}
		new_element->next = element->next;
		element->next = new_element;
	}
	
	// Adjust the size of the list to account for the inserted element
	list->size++;
	
	return 0;
}

int cllist_rem_next(cllist_t *list, cllist_element_t *element, void **data) {
	
	cllist_element_t *old_element;
	
	// Do not allow removal from an empty list
	if (list->size == 0) {
		return -1;
	}
	
	// Remove the element from the list
	*data = element->next->data;
	if (list->size == 1) {
		// Handle removing the last element
		old_element = list->tail;
		list->tail = NULL;
		
	} else if (element == NULL) {
		// Remove the head of the list
		old_element = cllist_head(list);
		list->tail->next = old_element->next;
		
	} else {
		// Handle removing other than the last element
		old_element = element->next;
		if (element->next == list->tail) {
			list->tail = element;
		}
		element->next = element->next->next;
	}
	
	// Free the storage allocated by the abstract datatype
	free(old_element);
	
	// Adjust the size of the list to account for the removed element
	list->size--;
	
	return 0;
}

int cllist_del_next(cllist_t *list, cllist_element_t *element) {
	
	void *data;
	
	if (cllist_rem_next(list, element, &data) != 0) {
		return -1;
	}
	
	list->dtor(data);
	
	return 0;
}


/***** Circular Doubly-Linked List Definitions *****/

cdllist_t *cdllist_create(void (*dtor)(void *data)) {
	
	// Allocate storage for the new circular doubly-linked list
	cdllist_t *list = malloc(sizeof(cdllist_t));
	if (list == NULL) {
		return NULL;
	}
	
	// Initialize default members
	list->size = 0;
	list->match = NULL;
	list->dtor = dtor;
	list->head = NULL;
	list->ref_count = 1;
	
	return list;
}

static void cdllist_dtor(cdllist_t *list) {
	
	void *data;
	
	// Remnove each element
	while (cdllist_size(list) > 0) {
		if(cdllist_remove(list, list->head, (void **) &data) == 0 && list->dtor != NULL) {
			// Call the destructor for the data
			list->dtor(data);
		}
	}
	
	// Deallocate memory for list
	free(list);
}

cdllist_t *cdllist_incref(cdllist_t *list) {
	
	// If list is not NULL, increment its ref_count
	if (list != NULL) {
		list->ref_count++;
	}
	
	return list;
}

void cdllist_decref(cdllist_t *list) {
	
	// Check that list is not NULL
	if (list == NULL) {
		return;
	}
	
	// Decrement its ref_count and destroy list if ref_count == 0
	if (--list->ref_count == 0) {
		cdllist_dtor(list);
	}
}

cdllist_element_t *cdllist_tail(cdllist_t *list) {
	
	if (list->head == NULL) {
		return NULL;
	} else {
		return list->head->prev;
	}
}

int cdllist_ins_next(cdllist_t *list, cdllist_element_t *element, const void *data) {
	
	cdllist_element_t *new_element;
	
	// Allocate storage for the new element
	if ((new_element = malloc(sizeof(cdllist_element_t))) == NULL) {
		return -1;
	}
	
	// Insert the new element into the list
	new_element->data = (void *) data;
	if (list->size == 0) {
		// Handle insertion when the list is empty
		new_element->next = new_element->prev = new_element;
		list->head = new_element;
	} else {
		// Handle insertion when the list is not empty

		if (element == NULL) {
			// Insertion should happen at the head of the list and the new element becomes the new head
			element = list->head->prev;
			list->head = new_element;
		}
		
		new_element->next = element->next;
		new_element->prev = element;
		element->next->prev = new_element;
		element->next = new_element;
	}
	
	// Adjust the size of the list to account for the inserted element
	list->size++;
	
	return 0;
}

int cdllist_ins_prev(cdllist_t *list, cdllist_element_t *element, const void *data) {
	
	cdllist_element_t *new_element;
	
	// Allocate storage for the new element
	if ((new_element = malloc(sizeof(cdllist_element_t))) == NULL) {
		return -1;
	}
	
	// Insert the new element into the list
	new_element->data = (void *) data;
	if (list->size == 0) {
		// Handle insertion when the list is empty
		new_element->next = new_element->prev = new_element;
		list->head = new_element;
		
	} else if (element == NULL) {
		// Handle insertion at the tail of the list
		new_element->prev = cdllist_tail(list);
		new_element->next = list->head;
		cdllist_tail(list)->next = new_element;
		list->head->prev = new_element;
		
	} else {
		// Handle insertion in the rest of the list
		new_element->prev = element->prev;
		new_element->next = element;
		
		if (element == list->head) {
			list->head = new_element;
		}
		
		element->prev->next = new_element;
		element->prev = new_element;
	}
	
	// Adjust the size of the list to account for the inserted element
	list->size++;
	
	return 0;
}

int cdllist_remove(cdllist_t *list, cdllist_element_t *element, void **data) {
	
	// Do not allow removal from an empty list
	if (list->size == 0) {
		return -1;
	}
	
	// Remove the element from the list
	*data = element->data;
	if (list->size == 1) {
		// Handle removing the last element
		list->head = NULL;
	} else {
		// Handle removing other than the last element
		if (element == NULL) {
			// Removal should happen at the head of the list
			element = list->head;
		}

		if (list->head == element) {
			// The head is being removed, so make element->next the new head
			list->head = element->next;
		}
		
		element->prev->next = element->next;
		element->next->prev = element->prev;
	}
	
	// Free the storage allocated by the abstract datatype
	free(element);
	
	// Adjust the size of the list to account for the removed element
	list->size--;
	
	return 0;
}

int cdllist_delete(cdllist_t *list, cdllist_element_t *element) {
	
	void *data;
	
	if (cdllist_remove(list, element, &data) != 0) {
		return -1;
	}
	
	list->dtor(data);
	
	return 0;
}







