#define _GNU_SOURCE

#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "PSD_Analysis.h"

#include "filemanager.h"
#include "parameters.h"
#include "plot.h"


/***** Declare global variables *****/

// Initialize option flags
static int verbose_flag = 0;
static int opt_dir_flag = 0;
static int datafile_endindex_flag = 0;
static int datarange_filename_flag = 0;
static int filter_proc_filename_flag = 0;
static int trigger_proc_filename_flag = 0;
static int calc_proc_filename_flag = 0;
static int preview_flag = 0;
static int multi_input_flag = 0;

// Declare option values
static char *opt_dir_name;
static long preview_index = 0;
static unsigned long multi_input_num = 0;

// Declare default values that may be overidden by a command line option
static char *data_basename = "data";
static long datafile_startindex = 1;
static long datafile_endindex = LONG_MAX;
static char *datafile_extension = ".txt";
static char *datarange_filename = "DataRange.txt";
static char *filter_proc_filename = "proc_filter.txt";
static char *filter_proc_basename = "current_data";
static char *trigger_proc_filename = "proc_trigger.txt";
static char *calc_proc_filename = "proc_calc.txt";
static char *multi_input_dr_base = "DataRange";
static char *multi_input_dr_ext = ".txt";
static char *multi_input_suffix = "_CH";

// Declare global manager object variables
static fm_manager_t *filemanager;
static param_list_tm_t *param_tm;
static psd_filter_tm_t *filtermanager;
static psd_trigger_tm_t *triggermanager;
static psd_calc_tm_t *calcmanager;

// Declare global pathname variables
static char cwd[PATH_MAX];
static char *datafolder;

// Declare global range structures
static struct psd_datarange_t range;
static struct psd_datarange_t *range_multi;

// Declare global procedure parameter lists
static param_list_t *filter_proc;
static param_list_t *trigger_proc;
static param_list_t *calc_proc;


// Declare miscellaneous global variables
static char *app_name;


/***** Declare appilcation level functions *****/

void fatal_err(const char *format, ...);

void cleanup_and_exit();

double process_data(long data_filenum, param_list_t *datasources, param_list_t **filter_outputs, param_list_t **trigger_outputs, param_list_t **calc_outputs);

void print_calc_outputs(long run_index, param_list_t *outputs);

void build_single_datarange();

void build_multi_datarange();

void preview_single_pulse();

void run_single_channel();

void run_multi_channel();


/***** Main Application *****/

int main(int argc, char **argv) {
	
	/***** Parse the command line options *****/
	app_name = argv[0];
	
	// Initialize long options
	static struct option long_options[] = {
		{"verbose", no_argument, &verbose_flag, 1},
		{"data-directory", required_argument, NULL, 'd'},
		{"data-name", required_argument, NULL, 'n'},
		{"data-start", required_argument, NULL, 's'},
		{"data-end", required_argument, NULL, 'e'},
		{"data-extension", required_argument, NULL, 'x'},
		{"data-range", required_argument, NULL, 'r'},
		{"filter-procedure", required_argument, NULL, 'f'},
		{"trigger-procedure", required_argument, NULL, 't'},
		{"calc-procedure", required_argument, NULL, 'c'},
		{"preview", required_argument, NULL, 'p'},
		{"multi-input", required_argument, NULL, 'm'},
		// The options below have no equivalent short option 
		{"filter-proc-basename", required_argument, NULL, CHAR_MAX + 1},
		{"multi-input-suffix", required_argument, NULL, CHAR_MAX + 2},
		{0, 0, 0, 0}
	};
	
	int c, error = 0;
	int option_index = 0;
	while ((c = getopt_long(argc, argv, "vd:n:s:e:x:r:f:t:c:p:m:", long_options, &option_index)) != -1) {
		switch (c) {
			case 'v': {
				verbose_flag = 1;
				break;
			}
			case 'd': {
				opt_dir_flag = 1;
				opt_dir_name = optarg;
				break;
			}
			case 'n': {
				data_basename = optarg;
				break;
			}
			case 's': {
				// Convert the string arguement
				errno = 0;
				char *endptr;
				datafile_startindex = strtol(optarg, &endptr, 10);
				if (*endptr != '\0') {
					fatal_err("%s: Error: invalid value of start index\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of start index is out of range\n", app_name);
				}
				break;
			}
			case 'e': {
				datafile_endindex_flag = 1;
				// Convert the string arguement
				errno = 0;
				char *endptr;
				datafile_endindex = strtol(optarg, &endptr, 10);
				if (*endptr != '\0') {
					fatal_err("%s: Error: invalid value of end index\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of end index is out of range\n", app_name);
				}
				break;
			}
			case 'x': {
				datafile_extension = optarg;
				break;
			}
			case 'r': {
				datarange_filename_flag = 1;
				datarange_filename = optarg;
				break;
			}
			case 'f': {
				filter_proc_filename_flag = 1;
				filter_proc_filename = optarg;
				break;
			}
			case 't': {
				trigger_proc_filename_flag = 1;
				trigger_proc_filename = optarg;
				break;
			}
			case 'c': {
				calc_proc_filename_flag = 1;
				calc_proc_filename = optarg;
				break;
			}
			case 'p': {
				preview_flag = 1;
				// Convert the string argument
				errno = 0;
				char *indexptr;
				preview_index = strtol(optarg, &indexptr, 10);
				if (*indexptr != '\0') {
					fatal_err("%s: Error: invalid value of preview index\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of preview index is out of range\n", app_name);
				}
				break;
			}
			case 'm': {
				multi_input_flag = 1;
				// Convert the string argument
				errno = 0;
				char *inputptr;
				long testinput = strtoul(optarg, &inputptr, 10);
				if (*inputptr != '\0') {
					fatal_err("%s: Error: invalid value of multi-input argument\n", app_name);
				} else if (errno != 0 || testinput <= 0) {
					fatal_err("%s: Error: value of multi-input argument is out of range\n", app_name);
				}
				multi_input_num = testinput;
				break;
			}
			case CHAR_MAX + 1: {
				filter_proc_basename = optarg;
				break;
			}
			case CHAR_MAX + 2: {
				multi_input_suffix = optarg;
				break;
			}
			case '?': {
				error = -1;
				break;
			}
		}
	}
	// Check if any errors occured during the parsing
	if (error == -1) {
		fatal_err("");
	} else {
		if (verbose_flag) {
			fprintf(stderr, "%s: command line options(s) succesfully parsed\n", app_name);
		}
	}
	
	
	/***** If the multi_input_flag flag is set, allocate all of the corresponding arrays ****/
	if (multi_input_flag) {
		range_multi = malloc(multi_input_num * sizeof(struct psd_datarange_t));
		
		
	}
	
	
	/***** Set up all the neccesary manager types *****/
	
	// Initialize the file manager object
	filemanager = fm_manager_create();
	if (filemanager == NULL) {
		fatal_err("%s: Error: error during creation of file manager\n", app_name);
	}
	// Initialize the parameter list type manager
	param_tm = param_list_tm_create();
	if (param_tm == NULL) {
		fatal_err("%s: Error: error during creation of parameter list type manager\n", app_name);
	}
	// Initialize the psd_filter type manager
	filtermanager = psd_filter_tm_create();
	if (filtermanager == NULL) {
		fatal_err("%s: Error: error during creation of filter type manager\n", app_name);
	}
	// Initialize the psd_trigger type manager
	triggermanager = psd_trigger_tm_create();
	if (triggermanager == NULL) {
		fatal_err("%s: Error: error during creation of trigger type manager\n", app_name);
	}
	// Initialize the psd_calc type manager
	calcmanager = psd_calc_tm_create();
	if (calcmanager == NULL) {
		fatal_err("%s: Error: error during creation of calculation type manager\n", app_name);
	}
	
	
	/***** Build the current data folder path *****/
	
	// Get the current working directory
	getcwd(cwd, sizeof(cwd));
	if (verbose_flag) {
		fprintf(stderr, "%s: current working directory is: %s\n", app_name, cwd);
	}
	
	// Build the data directory string
	if (opt_dir_flag) {
		asprintf(&datafolder, "%s/%s", cwd, basename(opt_dir_name));
		DIR *testdir;
		if ((testdir = opendir(datafolder)) == NULL) {
			fatal_err("%s: Error: directory '%s' does not exist\n", app_name, opt_dir_name);
		}
		closedir(testdir);
		
	} else {
		asprintf(&datafolder, "%s", cwd);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: data directory is: %s\n", app_name, datafolder);
	}
	
	
	/***** Load & parse the procedure file for the filter call list *****/
	
	// Build the path for the filter procedure file
	char *filter_proc_path;
	if (filter_proc_filename_flag) {
		asprintf(&filter_proc_path, "%s/%s", cwd, filter_proc_filename);
	} else {
		asprintf(&filter_proc_path, "%s/%s", datafolder, filter_proc_filename);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: filter procedure file path is: %s\n", app_name, filter_proc_path);
	}
	
	// Open the filter procedure file
	fm_fileref_t *filter_proc_ref = fm_manager_create_fileref_active(filemanager, filter_proc_path, FM_FILE_READ);
	if (filter_proc_ref == NULL) {
		fatal_err("%s: Error: filter procedure file '%s' does not exist\n", app_name, filter_proc_filename);
	}
	
	// Create a parameter list from the contents of the filter procedure file
	filter_proc = param_json_build_list_no_type("Filter Procedure", fm_fileref_stream(filter_proc_ref));
	if (filter_proc == NULL) {
		fatal_err("%s: Error encountered while building filter procedure parameter list from file '%s'\n", app_name, filter_proc_filename);
	}
	
	// Cleanup
	free(filter_proc_path);
	
	
	/***** Load & parse the procedure file for the trigger call list *****/
	
	// Build the path for the trigger procedure file
	char *trigger_proc_path;
	if (trigger_proc_filename_flag) {
		asprintf(&trigger_proc_path, "%s/%s", cwd, trigger_proc_filename);
	} else {
		asprintf(&trigger_proc_path, "%s/%s", datafolder, trigger_proc_filename);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: trigger procedure file path is: %s\n", app_name, trigger_proc_path);
	}
	
	// Open the trigger procedure file
	fm_fileref_t *trigger_proc_ref = fm_manager_create_fileref_active(filemanager, trigger_proc_path, FM_FILE_READ);
	if (trigger_proc_ref == NULL) {
		fatal_err("%s: Error: trigger procedure file '%s' does not exist\n", app_name, trigger_proc_filename);
	}
	
	// Create a parameter list from the contents of the trigger procedure file
	trigger_proc = param_json_build_list_no_type("Trigger Procedure", fm_fileref_stream(trigger_proc_ref));
	if (trigger_proc == NULL) {
		fatal_err("%s: Error encountered while building trigger procedure parameter list from file '%s'\n", app_name, trigger_proc_filename);
	}
	
	// Cleanup
	free(trigger_proc_path);
	
	
	/***** Load & parse the procedure file for the calculation call list *****/
	
	// Build the path for the calculation procedure file
	char *calc_proc_path;
	if (calc_proc_filename_flag) {
		asprintf(&calc_proc_path, "%s/%s", cwd, calc_proc_filename);
	} else {
		asprintf(&calc_proc_path, "%s/%s", datafolder, calc_proc_filename);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: calculation procedure file path is: %s\n", app_name, calc_proc_path);
	}
	
	// Open the calculation procedure file
	fm_fileref_t *calc_proc_ref = fm_manager_create_fileref_active(filemanager, calc_proc_path, FM_FILE_READ);
	if (calc_proc_ref == NULL) {
		fatal_err("%s: Error: calculation procedure file '%s' does not exist\n", app_name, calc_proc_filename);
	}
	
	// Create a parameter list from the contents of the calculation procedure file
	calc_proc = param_json_build_list_no_type("Calculation Procedure", fm_fileref_stream(calc_proc_ref));
	if (calc_proc == NULL) {
		fatal_err("%s: Error encountered while building calculation procedure parameter list from file '%s'\n", app_name, calc_proc_filename);
	}
	
	// Cleanup
	free(calc_proc_path);
	
	
	/***** Based on the option flags, call the corresponding function to handle the rest of the data processing *****/
	if (preview_flag) {
		preview_single_pulse();
	} else if (multi_input_flag) {
		run_multi_channel();
	} else {
		run_single_channel();
	}
	
	

	
}


/**** Define Application Level Functions *****/

double process_data(long data_filenum, param_list_t *datasources, param_list_t **filter_outputs, param_list_t **trigger_outputs, param_list_t **calc_outputs) {
	
	// Build a filter call list for the point list
	psd_filter_call_list_t *filter_call_list = psd_filter_tm_build_call_list(filtermanager, filter_proc, datasources);
	if (filter_call_list == NULL) {
		fatal_err("%s: Error building filter call list for current data file #%ld\n", app_name, data_filenum);
	}
	
	// Execute the filter call list
	if (psd_filter_call_list_exec(filter_call_list, filter_outputs) == NULL) {
		fatal_err("%s: Error executing filter call list for current data file #%ld\n", app_name, data_filenum);
	}
	
	// Build a trigger call list for the filter outputs
	psd_trigger_call_list_t *trigger_call_list = psd_trigger_tm_build_call_list(triggermanager, trigger_proc, *filter_outputs);
	if (trigger_call_list == NULL) {
		fatal_err("%s: Error building trigger call list for current data file #%ld\n", app_name, data_filenum);
	}
	
	// Execute the trigger call list
	int trigger_exec_result = psd_trigger_call_list_exec(trigger_call_list, trigger_outputs);
	if (trigger_exec_result != 0) {
		fatal_err("%s: Error executing trigger call list for current data file #%ld\n", app_name, data_filenum);
	}
	
	// Build a calculation call list for the trigger outputs
	psd_calc_call_list_t *calc_call_list = psd_calc_tm_build_call_list(calcmanager, calc_proc, NULL, *trigger_outputs);
	if (calc_call_list == NULL) {
		fatal_err("%s: Error building calculation call list for current data file #%ld\n", app_name, data_filenum);
	}
	
	// Execute the calculation call list
	double calc_exec_result = psd_calc_call_list_exec(calc_call_list, calc_outputs);
	
	// Cleanup
	psd_filter_call_list_decref(filter_call_list);
	psd_trigger_call_list_decref(trigger_call_list);
	psd_calc_call_list_decref(calc_call_list);
	
	return calc_exec_result;
}

void print_calc_outputs(long run_index, param_list_t *outputs) {
	
	param_list_p *result_pos = param_list_first(outputs);
	
	// Print the first entry in the parameter list
	fprintf(stdout, "%ld, %.10e", run_index, param_get_real(param_list_get_param(result_pos)));
	
	if ((result_pos = param_list_next(result_pos)) == NULL) {
		fprintf(stdout, "\n");
	} else {
		do {
			
			fprintf(stdout, ", %.10e", param_get_real(param_list_get_param(result_pos)));
			
			
		} while ((result_pos = param_list_next(result_pos)));
		fprintf(stdout, "\n");
	}
	
}

void build_single_datarange() {
	
	// Build the path for the data range file
	char *datarange_path;
	if (datarange_filename_flag) {
		asprintf(&datarange_path, "%s/%s", cwd, datarange_filename);
	} else {
		asprintf(&datarange_path, "%s/%s", datafolder, datarange_filename);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: data range file path is: %s\n", app_name, datarange_path);
	}
	
	// Create a range structure from the json file
	int datarange_err;
	range = psd_datarange_json_build_via_param_list(param_tm, filemanager, datarange_path, NULL, &datarange_err);
	free(datarange_path);
	switch (datarange_err) {
		case 0:
			break;
		case -2: {
			fatal_err("%s: Error: data range file '%s' does not exist\n", app_name, datarange_filename);
		}
		case -3: {
			fatal_err("%s: Error encountered while parsing data range file: '%s'\n", app_name, datarange_filename);
		}
		default:
			fatal_err("%s: Error encountered during creation of data range structure", app_name);
	}
}

void build_multi_datarange() {
	
	for (unsigned long i = 0; i < multi_input_num; i++) {
		
		// Build the multi input file name
		char *multi_dr_filename;
		asprintf(&multi_dr_filename, "%s%s%lu%s", multi_input_dr_base, multi_input_suffix, i + 1, multi_input_dr_ext);
		
		// Build the path for the data range file
		char *multi_dr_path;
		if (datarange_filename_flag) {
			asprintf(&multi_dr_path, "%s/%s", cwd, multi_dr_filename);
		} else {
			asprintf(&multi_dr_path, "%s/%s", datafolder, multi_dr_filename);
		}
		if (verbose_flag) {
			fprintf(stderr, "%s: data range %lu file path is: %s\n", app_name, i + 1, multi_dr_path);
		}
		
		// Create a range structure from the json file
		int datarange_err;
		range_multi[i] = psd_datarange_json_build_via_param_list(param_tm, filemanager, multi_dr_path, NULL, &datarange_err);
		free(multi_dr_path);
		switch (datarange_err) {
			case 0:
				break;
			case -2: {
				fatal_err("%s: Error: data range file '%s' does not exist\n", app_name, multi_dr_filename);
			}
			case -3: {
				fatal_err("%s: Error encountered while parsing data range file: '%s'\n", app_name, multi_dr_filename);
			}
			default:
				fatal_err("%s: Error encountered during creation of data range structure", app_name);
		}
		
		// Cleanup
		free(multi_dr_filename);
	}
	
}

void preview_single_pulse() {
	
	if (verbose_flag) {
		printf("%s: PREVIEW MODE ACTIVATED\n", app_name);
	}
	
	/***** Build a range structure from the data range json file *****/
	if (multi_input_flag == 0) {
		build_single_datarange();
	} else {
		build_multi_datarange();
	}
	
	/***** Create the datasources parameter list *****/
	
	param_list_t *datasources = param_list_create("Datasources");
	param_list_t *preview_filter_outputs;
	param_list_t *preview_trigger_outputs;
	param_list_t *preview_calc_outputs;
	double preview_calc_result;
	
	if (multi_input_flag == 0) {
		
		// Build the file name of the preview file
		char *datapath;
		asprintf(&datapath, "%s/%s%ld%s", datafolder, data_basename, preview_index, datafile_extension);
		if (verbose_flag) {
			fprintf(stderr, "%s: datafile path is: %s\n", app_name, datapath);
		}
		
		// Create a file reference
		fm_fileref_t *datafile = fm_manager_create_fileref_active(filemanager, datapath, FM_FILE_READ);
		if (datafile == NULL) {
			fatal_err("%s: Error: no data file found for the path: %s\n", app_name, datapath);
		}
		free(datapath);
		const char *data_filename = fm_fileref_name(datafile);
		
		// Convert the data file to a point list & add it to datasources
		point_list_t *point_data = read_hex_to_point_list(fm_fileref_stream(datafile), range);
		if (point_data == NULL) {
			fatal_err("%s: Error: conversion of hexadecimal data file '%s' failed\n", app_name, data_filename);
		}
		param_list_set_value(datasources, "current_data", PARAM_VALUE_OBJECT, point_data, sizeof(point_list_t *), point_list_decref_void);
		
		// Run the analysis on the data
		
		preview_calc_result = process_data(preview_index, datasources, &preview_filter_outputs, &preview_trigger_outputs, &preview_calc_outputs);
		if (isnan(preview_calc_result) != 0) {
			fprintf(stderr, "%s: Error executing calculation call list for current data file '%s'\n", app_name, data_filename);
		} else if (isfinite(preview_calc_result) == 0) {
			fprintf(stderr, "%s: Error: Calculation result for current data file '%s' is out of range\n", app_name, data_filename);
		} 
		
	} else {
		
		// Build the datasources list
		for (unsigned long i = 0; i < multi_input_num; i++) {
			
			char *datapath;
			asprintf(&datapath, "%s/%s%s%lu_%ld%s", datafolder, data_basename, multi_input_suffix, i + 1, preview_index, datafile_extension);
			if (verbose_flag) {
				fprintf(stderr, "%s: datafile path %lu is: %s\n", app_name, i + 1, datapath);
			}
			
			// Create a file reference
			fm_fileref_t *datafile = fm_manager_create_fileref_active(filemanager, datapath, FM_FILE_READ);
			if (datafile == NULL) {
				fatal_err("%s: Error: no data file found for the path: %s\n", app_name, datapath);
			}
			free(datapath);
			const char *data_filename = fm_fileref_name(datafile);
			
			// Convert the data file to a point list & add it to datasources
			point_list_t *point_data = read_hex_to_point_list(fm_fileref_stream(datafile), range_multi[i]);
			if (point_data == NULL) {
				fatal_err("%s: Error: conversion of hexadecimal data file '%s' failed\n", app_name, data_filename);
			}
			char *dataname;
			asprintf(&dataname, "%s%s%lu", filter_proc_basename, multi_input_suffix, i + 1);
			param_list_set_value(datasources, dataname, PARAM_VALUE_OBJECT, point_data, sizeof(point_list_t *), point_list_decref_void);
			free(dataname);
			
		}
		
		preview_calc_result = process_data(preview_index, datasources, &preview_filter_outputs, &preview_trigger_outputs, &preview_calc_outputs);
		if (isnan(preview_calc_result) != 0) {
			fprintf(stderr, "%s: Error executing calculation call list for current data #%ld\n", app_name, preview_index);
		} else if (isfinite(preview_calc_result) == 0) {
			fprintf(stderr, "%s: Error: Calculation result for current data #%ld is out of range\n", app_name, preview_index);
		}
		
	}
	
	// If execution of the calculation call list did not fail, output the results to the command line
	if (isfinite(preview_calc_result)) {
		print_calc_outputs(preview_index, preview_calc_outputs);
	}
	

	// Generate a plot for each of the point lists stored in datasources
	param_list_p *datasources_p = param_list_first(datasources);
	do {
		
		// Generate a plot for the modified point data
		point_list_t *plot_data = param_get_object(param_list_get_param(datasources_p));
		point_list_plot_t *preview_plot = point_list_plot_create(plot_data);
		if (preview_plot == NULL) {
			fatal_err("%s: Error: failed to create plot for preview data\n", app_name);
		}
		
		// Draw crosshairs for all the trigger points found in the trigger output list
		param_list_p *trigger_pos = param_list_first(preview_trigger_outputs);
		do {
			point_list_p *crosshair = (point_list_p *) param_get_pointer(param_list_get_param(trigger_pos));
			if (crosshair) {
				point_list_plot_draw_crosshair(preview_plot, point_list_get_point_x(crosshair), point_list_get_point_y(crosshair), 0.025);
			}
			
		} while ((trigger_pos = param_list_next(trigger_pos)));
		
		point_list_plot_refresh(preview_plot);
		point_list_plot_decref(preview_plot);

	} while ((datasources_p = param_list_next(datasources_p)));
	
	// Cleanup
	param_list_decref(preview_filter_outputs);
	param_list_decref(preview_trigger_outputs);
	param_list_decref(preview_calc_outputs);
	param_list_decref(datasources);
	point_list_plot_end();
	
	cleanup_and_exit();
}

void run_single_channel() {
	
	/***** Build a range structure from the data range json file *****/
	build_single_datarange();
	
	/***** Build the list of data resources *****/
	
	// Search within the data folder to find all of the pulse data files
	if (verbose_flag) {
		fprintf(stderr, "%s: data file basename is: %s\n", app_name, data_basename);
	}
	
	fm_reflist_t *datafiles = fm_reflist_create();
	
	for (long i = datafile_startindex; i <= datafile_endindex; i++) {
		
		// Build the file name
		char *datapath;
		asprintf(&datapath, "%s/%s%ld%s", datafolder, data_basename, i, datafile_extension);
		
		// Create the file reference
		fm_fileref_t *datafile_new = fm_manager_create_fileref_active(filemanager, datapath, FM_FILE_READ);
		if (datafile_new == NULL) {

			// Handle the datafile not being found
			if (datafile_endindex_flag == 0 && i != datafile_startindex) {
				// This is the default behavior where no end index is specified
				if (verbose_flag) {
					fprintf(stderr, "%s: No file found for the path: %s; ending search\n", app_name, datapath);
				}
				free(datapath);
				break;
				
			} else {
				fatal_err("%s: Error: no data file found for the path: %s\n", app_name, datapath);
			}
		}
		
		// Add the file to the reference list
		fm_reflist_ins_next(datafiles, fm_reflist_last(datafiles), datafile_new);
		
		// Cleanup
		free(datapath);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: Number of files in data set is: %zu\n", app_name, fm_reflist_size(datafiles));
	}
	
	
	/***** Run the analysis for every entry in the datafiles list *****/
	
	fm_reflist_p *position = fm_reflist_first(datafiles);
	
	long error_count = 0;
	long outofrange_count = 0;
	long run_index = datafile_startindex;
	
	do {
		
		// Retrieve the current file reference
		fm_fileref_t *current_ref = fm_reflist_get_fileref(position);
		const char *current_filename = fm_fileref_name(current_ref);
		if (verbose_flag) {
			fprintf(stderr, "%s: processing data file '%s' in '%s'\n", app_name, current_filename, basename(datafolder));
		}
		
		// Convert the data corresponding to the current file reference to a point list
		point_list_t *current_data = read_hex_to_point_list(fm_fileref_stream(current_ref), range);
		if (current_data == NULL) {
			fatal_err("%s: Error: conversion of hexadecimal data file '%s' failed\n", app_name, current_filename);
		}
		
		// Create a param list that contains the current point list
		param_list_t *datasources = param_list_create("datasources");
		param_list_set_value(datasources, "current_data", PARAM_VALUE_OBJECT, current_data, sizeof(point_list_t *), point_list_decref_void);
		
		// Run the analyis on the current data
		param_list_t *current_filter_outputs;
		param_list_t *current_trigger_outputs;
		param_list_t *current_calc_outputs;
		double calc_exec_result = process_data(run_index, datasources, &current_filter_outputs, &current_trigger_outputs, &current_calc_outputs);
		if (isnan(calc_exec_result) != 0) {
			error_count++;
			fprintf(stderr, "%s: Error executing calculation call list for current data file '%s'\n", app_name, current_filename);
		} else if (isfinite(calc_exec_result) == 0) {
			outofrange_count++;
			fprintf(stderr, "%s: Error: Calculation result for current data file '%s' is out of range\n", app_name, current_filename);
		}
		
		// If execution of the calculation call list did not fail, output the results to the command line
		if (isfinite(calc_exec_result)) {
			print_calc_outputs(run_index, current_calc_outputs);
		}
		
		// Cleanup
		param_list_decref(datasources);
		param_list_decref(current_filter_outputs);
		param_list_decref(current_trigger_outputs);
		param_list_decref(current_calc_outputs);
		
		// Update the run index
		run_index++;
		
	} while ((position = fm_reflist_next(position)));
	
	if (verbose_flag) {
		fprintf(stderr, "%s: Total number of errors: %ld\n", app_name, error_count);
		fprintf(stderr, "%s: Total number of out of range results: %ld\n", app_name, outofrange_count);
	}
	
	
	/***** Free all remaining resources *****/
	fm_reflist_decref(datafiles);
	
	cleanup_and_exit();
	
	
}

void run_multi_channel() {
	
	/***** Build a range structure from the data range json file *****/
	build_multi_datarange();
	
	/***** Build the list of data resources *****/
	
	// Create an array to hold the file reference list for each input run_multi_channel
	fm_reflist_t **datafiles = malloc(multi_input_num * sizeof(fm_reflist_t *));
	
	// Search within the data folder to find all of the pulse data files
	if (verbose_flag) {
		fprintf(stderr, "%s: data file basename is: %s\n", app_name, data_basename);
	}
	
	for (unsigned long input_num = 0; input_num < multi_input_num; input_num++) {
		
		// Create a file reference list for the current input channel
		datafiles[input_num] = fm_reflist_create();
		
		for (long i = datafile_startindex; i <= datafile_endindex; i++) {
			
			// Build the file name
			char *datapath;
			asprintf(&datapath, "%s/%s%s%lu_%ld%s", datafolder, data_basename, multi_input_suffix, input_num + 1, i, datafile_extension);
			if (verbose_flag) {
				fprintf(stderr, "%s: datafile path %lu is: %s\n", app_name, input_num + 1, datapath);
			}
			
			// Create the file reference
			fm_fileref_t *datafile_new = fm_manager_create_fileref_active(filemanager, datapath, FM_FILE_READ);
			if (datafile_new == NULL) {
				
				// Handle the datafile not being found
				if (datafile_endindex_flag == 0 && i != datafile_startindex) {
					// This is the default behavior where no end index is specified
					if (verbose_flag) {
						fprintf(stderr, "%s: No file found for the path: %s; ending search\n", app_name, datapath);
					}
					free(datapath);
					break;
					
				} else {
					fatal_err("%s: Error: no data file found for the path: %s\n", app_name, datapath);
				}
				
			}
			
			// Add the file to the reference list
			fm_reflist_ins_next(datafiles[input_num], fm_reflist_last(datafiles[input_num]), datafile_new);
			
			// Cleanup
			free(datapath);
			
		}
		
		if (verbose_flag) {
			fprintf(stderr, "%s: Number of files found for input #%lu is: %zu\n", app_name, input_num + 1, fm_reflist_size(datafiles[input_num]));
		}
		
	}
	
	// Check that all of the file reference list are of identical size
	size_t prev_size = fm_reflist_size(datafiles[0]);
	for (unsigned long input_num = 1; input_num < multi_input_num; input_num++) {
		size_t test_size = fm_reflist_size(datafiles[input_num]);
		if (test_size != prev_size) {
			fatal_err("%s: Error: inconsistent number of files found for input channel #%lu\n", app_name, input_num);
		}
		prev_size = test_size;
	}
	
	
	/***** Run the analyis for every corresponding entry in the datafiles lists *****/
	
	// Allocate and populate an array to hold the reflist position pointers
	fm_reflist_p **positions = malloc(multi_input_num * sizeof(fm_reflist_p *));
	for (unsigned long input_num = 0; input_num < multi_input_num; input_num++) {
		positions[input_num] = fm_reflist_first(datafiles[input_num]);	
	}
	
	long error_count = 0;
	long outofrange_count = 0;
	long run_index = datafile_startindex;
	
	do {
		
		// Build the datasources list for the current data index
		param_list_t *datasources = param_list_create("datasources");
		
		for (unsigned long input_num = 0; input_num < multi_input_num; input_num++) {
			
			// Retrieve the current file reference
			fm_fileref_t *current_ref = fm_reflist_get_fileref(positions[input_num]);
			const char *current_filename = fm_fileref_name(current_ref);
			if (verbose_flag) {
				fprintf(stderr, "%s: processing data file '%s' in '%s'\n", app_name, current_filename, basename(datafolder));
			}
			
			// Convert the data corresponding to the current file reference to a point list
			point_list_t *current_data = read_hex_to_point_list(fm_fileref_stream(current_ref), range_multi[input_num]);
			if (current_data == NULL) {
				fatal_err("%s: Error: conversion of hexadecimal data file '%s' failed\n", app_name, current_filename);
			}
			
			// Add the converted data to the datasources list
			char *dataname;
			asprintf(&dataname, "%s%s%lu", filter_proc_basename, multi_input_suffix, input_num + 1);
			param_list_set_value(datasources, dataname, PARAM_VALUE_OBJECT, current_data, sizeof(point_list_t *), point_list_decref_void);
			free(dataname);
			
		}
		
		// Run the analysis for the current datasources list
		param_list_t *current_filter_outputs;
		param_list_t *current_trigger_outputs;
		param_list_t *current_calc_outputs;
		double calc_exec_result = process_data(run_index, datasources, &current_filter_outputs, &current_trigger_outputs, &current_calc_outputs);
		if (isnan(calc_exec_result) != 0) {
			error_count++;
			fprintf(stderr, "%s: Error executing calculation call list for current data #%ld\n", app_name, run_index);
		} else if (isfinite(calc_exec_result) == 0) {
			outofrange_count++;
			fprintf(stderr, "%s: Error: Calculation result for current data #%ld is out of range\n", app_name, run_index);
		}
		
		// If execution of the calculation call list did not fail, output the results to the command line
		if (isfinite(calc_exec_result)) {
			print_calc_outputs(run_index, current_calc_outputs);
		}
		
		
		// Cleanup
		param_list_decref(datasources);
		param_list_decref(current_filter_outputs);
		param_list_decref(current_trigger_outputs);
		param_list_decref(current_calc_outputs);
		
		// Update the run index
		run_index++;
		
		// Update all but the first position pointers
		for (unsigned long input_num = 1; input_num < multi_input_num; input_num++) {
			positions[input_num] = fm_reflist_next(positions[input_num]);	
		}
		
	} while ((positions[0] = fm_reflist_next(positions[0])));
	
	if (verbose_flag) {
		fprintf(stderr, "%s: Total number of errors: %ld\n", app_name, error_count);
		fprintf(stderr, "%s: Total number of out of range results: %ld\n", app_name, outofrange_count);
	}
	
	
	/***** Free all remaining resources *****/
	
	for (unsigned long input_num = 0; input_num < multi_input_num; input_num++) {
		fm_reflist_decref(datafiles[input_num]);	
	}
	free(datafiles);
	free(positions);
	
	cleanup_and_exit();
}

void fatal_err(const char *format, ...) {
	// Print error message to stderr and call exit
	va_list ap;
	va_start(ap, format);
	vfprintf(stderr, format, ap);
	va_end(ap);
	
	exit(EXIT_FAILURE);
}

void cleanup_and_exit() {
	
	// If the multi_input_flag is set, free all corresponding arrays
	if (multi_input_flag) {
		free(range_multi);
	}
	
	// Free the global manager objects
	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	psd_filter_tm_decref(filtermanager);
	psd_trigger_tm_decref(triggermanager);
	psd_calc_tm_decref(calcmanager);
	
	// Free global path variables
	free(datafolder);
	
	// Free global procedure parameter lists
	param_list_decref(filter_proc);
	param_list_decref(trigger_proc);
	param_list_decref(calc_proc);

	
	exit(EXIT_SUCCESS);
}