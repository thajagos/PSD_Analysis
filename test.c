#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "PSD_Analysis.h"

#include "filemanager.h"
#include "parameters.h"
#include "plot.h"

int main(int argc, char **argv) {
	
	// Initialize the file manager object
	fm_manager_t *filemanager = fm_manager_create();
	
	// Initialize the parameter list type manager
	param_list_tm_t *param_tm = param_list_tm_create();
	
	// Get the current working directory
	char cwd[4096];
	getcwd(cwd, sizeof(cwd));
	printf("Current working directory is: %s\n", cwd);
	
	// Build tihe data directory string
	char *datadir = "testdata";
	char *datafolder;
	asprintf(&datafolder, "%s/%s", cwd, datadir);
	printf("Data directory is: %s\n", datafolder);
	
	// Create a list of file references to hold all of the data files to be accessed
	fm_reflist_t *fileref_list = fm_reflist_create();
	for (size_t i = 1; i <= 25; i++) {
		
		// Build the file name
		char *dataname = "data";
		char *extension = ".txt";
		char *datapath;
		asprintf(&datapath, "%s/%s%zu%s", datafolder, dataname, i, extension);
		
		// Create the file reference
		fm_fileref_t *newfile = fm_manager_create_fileref_inactive(filemanager, datapath, FM_FILE_READ);
		
		// Add the file to the refrence list
		fm_reflist_ins_next(fileref_list, fm_reflist_last(fileref_list), newfile);
		fm_fileref_incref(newfile);
		
		// Cleanup
		free(datapath);
	}
	
	// Build the path for the data range json text file & 
	char *datarange_filename = "DataRange.txt";
	char *datarange_path;
	asprintf(&datarange_path, "%s/%s", datafolder, datarange_filename);
	printf("Data range file path is: %s\n", datarange_path);
	
	// Create a range structure from the json file
	param_list_t *datarange_param;
	struct psd_datarange_t range = psd_datarange_json_build_via_param_list(param_tm, filemanager, datarange_path, &datarange_param);
	free(datarange_path);
	param_list_decref(datarange_param);
	
	// Convert the first file in the reference list to a point list
	fm_fileref_t *first = fm_reflist_get_fileref(fm_reflist_first(fileref_list));
	point_list_t *data1 = read_hex_to_point_list(fm_fileref_stream(first), range);
	printf("Size of new point list is: %zu\n", point_list_size(data1));
	
	/*
	// Plot the point list
	point_list_plot_t *plot = point_list_plot_create(data1);
	point_list_plot_refresh(plot);
	point_list_plot_decref(plot);
	*/
	
	// Load and parse a procedure file
	char *procedure_filename = "procedure_example.txt";
	char *procedure_path;
	asprintf(&procedure_path, "%s/%s", cwd, procedure_filename);
	printf("Procedure path is: %s\n", procedure_path);
	param_list_t *procedure = param_json_build_list_no_type("Procedure", fm_fileref_stream(fm_manager_create_fileref_active(filemanager, procedure_path, FM_FILE_READ)));
	if (procedure) {
		param_list_print_values(procedure, stdout);
	} else {
		printf("Error creating procedure parameter list!\n");
	}
	free(procedure_path);
	param_list_decref(procedure);
	
	// Cleanup
 	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	fm_reflist_decref(fileref_list);
	point_list_decref(data1);
	free(datafolder);
	
	return 0;
}