#define _GNU_SOURCE

#include <stdio.h>

#include "data_abstract.h"

int main(int argc, char **argv) {
	
	cdllist_t *list = cdllist_create(&free);
	
	for (int i = 1; i <= 10; i++) {
	
	char *string;
	asprintf(&string, "This is string #%d", i);
	
	cdllist_ins_next(list, cdllist_tail(list), string);
	//cdllist_ins_prev(list, NULL, string);
	}
	
	cdllist_element_t *position = cdllist_head(list);
	do {
		
		printf("%s\n", (char *) cdllist_data(position));
		
	} while ((position = cdllist_next(position)) != cdllist_head(list));
	
	double number = 10.0 / 3.0;
	
	printf("Decimal Value is %g\n", number);
	printf("Hex Value is %a\n", number);
	
	char *hexstring = "0x1.aaaaaaaaaaaabp+1";
	double converted = atof(hexstring);
	printf("Decimal Value of converted is %g\n", converted);
	
	cdllist_decref(list);
}