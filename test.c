#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "PSD_Analysis.h"

#include "filemanager.h"
#include "plot.h"

int main(int argc, char **argv) {
	
	// Initialize the file manager object
	fm_manager_t *filemanager = fm_manager_create();
	
	// Print the maximum allowed number of active files
	printf("Maximum allowed number of active files is: %zu\n", fm_manager_maxactive(filemanager));
	
	// Create a file refrence list object to hold all of the data files to be accessed
	fm_reflist_t *fileref_list = fm_reflist_create();
	
	// Get the current working directory
	char cwd[4096];
	getcwd(cwd, sizeof(cwd));
	printf("Current working directory is: %s\n", cwd);
	
	// Build tihe data directory string
	char *datadir = "testdata";
	char *datafolder;
	asprintf(&datafolder, "%s/%s", cwd, datadir);
	printf("Data directory is: %s\n", datafolder);
	
	for (size_t i = 1; i <= 25; i++) {
		
		// Build the file name
		char *dataname = "data";
		char *extension = ".txt";
		char *datapath;
		asprintf(&datapath, "%s/%s%zu%s", datafolder, dataname, i, extension);
		
		// Create the file reference
		fm_fileref_t *newfile = fm_manager_create_fileref_inactive(filemanager, datapath, FM_FILE_READ);
		printf("File pointer to newly activated file is: %p\n", (void *) fm_fileref_stream(newfile));
		
		// Add the file to the refrence list
		fm_reflist_ins_next(fileref_list, fm_reflist_last(fileref_list), newfile);
		fm_fileref_incref(newfile);
		
		// Cleanup
		free(datapath);
	}
	
	// Print the active & inactive file lists
	printf("Active File List:\n");
	if (fm_manager_active_size(filemanager) == 0) {
		printf("There are no active files in the manager!\n");
	} else {
		fm_manager_print_active_paths(filemanager, stdout);
	}
	printf("Inactive File List:\n");
	if (fm_manager_inactive_size(filemanager) == 0) {
		printf("There are no inactive files in the manager!\n");
	} else {
		fm_manager_print_inactive_paths(filemanager, stdout);
	}
	
	// Print the overall file list
	printf("Accessed Files:\n");
	if(fm_reflist_size(fileref_list) == 0) {
		printf("There are no file in fileref_list!\n");
	} else {
		fm_reflist_print_paths(fileref_list, stdout);
	}
	
	// Convert the first file in the reference list to a point list
	fm_fileref_t *first = fm_reflist_get_fileref(fm_reflist_first(fileref_list));
	point_list_t *data1 = read_hex_to_point_list(fm_fileref_stream(first), -5.76E-9, 2E-11, 0.402, 0.00536, false);
	printf("Size of new point list is: %zu\n", point_list_size(data1));
	point_list_plot_t *plot = point_list_plot_create(data1);
	point_list_plot_refresh(plot);
	
	// Cleanup
 	fm_manager_decref(filemanager);
	fm_reflist_decref(fileref_list);
	point_list_decref(data1);
	free(datafolder);
	point_list_plot_decref(plot);
	
	return 0;
}