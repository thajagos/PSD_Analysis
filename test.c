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
	
	// Build the path for the data range json text file & create an active file reference
	char *datarange_filename = "DataRange.txt";
	char *datarange_path;
	asprintf(&datarange_path, "%s/%s", datafolder, datarange_filename);
	printf("Data range file path is: %s\n", datarange_path);
	fm_fileref_t *datarange_file = fm_manager_create_fileref_active(filemanager, datarange_path, FM_FILE_READ);
	free(datarange_path);
	
	// Define a parameter list type to hold the data range data
	param_list_tm_define_type(param_tm, "DataRange", "Extended Range?", PARAM_VALUE_BOOL, "WPOS", PARAM_VALUE_INT, "XOR", PARAM_VALUE_REAL, "XINC", PARAM_VALUE_REAL, "YOR", PARAM_VALUE_REAL, "YINC", PARAM_VALUE_REAL, NULL);
	printf("Number of defined parameter types is: %zu\n", param_list_tm_size(param_tm));
	
	// Build a parameter list from the data range file using the defined parameter type
	param_data_t *datarange_resource = param_data_json_create(param_tm, fm_fileref_stream(datarange_file));
	param_list_t *datarange_param = param_data_build_list_for_type(datarange_resource, "DataRange");
	param_data_decref(datarange_resource);
	
	// Build a psd_datarange_t struct from the parameter list
	
	struct psd_datarange_t range; //= {-5.76E-9, 2E-11, 0.402, 0.00536, true, 402};
	
	range.xor = param_list_get_real(datarange_param, "XOR");
	range.xinc = param_list_get_real(datarange_param, "XINC");
	range.yor = param_list_get_real(datarange_param, "YOR");
	range.yinc = param_list_get_real(datarange_param, "YINC");
	range.ext_range = param_list_get_bool(datarange_param, "Extended Range?");
	range.wpos = param_list_get_int(datarange_param, "WPOS");
	
	// Convert the first file in the reference list to a point list
	fm_fileref_t *first = fm_reflist_get_fileref(fm_reflist_first(fileref_list));
	point_list_t *data1 = read_hex_to_point_list(fm_fileref_stream(first), range);
	printf("Size of new point list is: %zu\n", point_list_size(data1));
	

	// Plot the point list
	point_list_plot_t *plot = point_list_plot_create(data1);
	point_list_plot_refresh(plot);
	point_list_plot_decref(plot);
	
	
	// Cleanup
 	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	fm_reflist_decref(fileref_list);
	point_list_decref(data1);
	free(datafolder);
	
	return 0;
}