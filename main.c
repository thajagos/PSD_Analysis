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

void fatal_err(const char *format, ...) {
	// Print error message to stderr and call exit
	va_list ap;
	va_start(ap, format);
	vfprintf(stderr, format, ap);
	va_end(ap);
	
	exit(EXIT_FAILURE);
}

int main(int argc, char **argv) {
	
	/***** Parse the command line options *****/
	
	// Initialize option flags
	static int verbose_flag = 0;
	static int opt_dir_flag = 0;
	static int datafile_endindex_flag = 0;
	static int datarange_filename_flag = 0;
	static int filter_proc_filename_flag = 0;
	static int trigger_proc_filename_flag = 0;
	static int calc_proc_filename_flag = 0;
	
	// Declare option values
	char *opt_dir_name;
	
	// Declare default values that may be overidden by a command line option
	char *data_basename = "data";
	long datafile_startindex = 1;
	long datafile_endindex = LONG_MAX;
	char *datafile_extension = ".txt";
	char *datarange_filename = "DataRange.txt";
	char *filter_proc_filename = "proc_filter.txt";
	char *trigger_proc_filename = "proc_trigger.txt";
	char *calc_proc_filename = "proc_calc.txt";
	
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
		{0, 0, 0, 0}
	};
	
	int c, error = 0;
	int option_index = 0;
	while ((c = getopt_long(argc, argv, "vd:n:s:e:x:r:f:t:c:", long_options, &option_index)) != -1) {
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
					fatal_err("%s: Error: invalid value of start index\n", argv[0]);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of start index is out of range\n", argv[0]);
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
					fatal_err("%s: Error: invalid value of end index\n", argv[0]);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of end index is out of range\n", argv[0]);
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
			fprintf(stderr, "%s: command line options(s) succesfully parsed\n", argv[0]);
		}
	}
	
	
	/***** Set up all the neccesary manager types *****/
	
	// Initialize the file manager object
	fm_manager_t *filemanager = fm_manager_create();
	if (filemanager == NULL) {
		fatal_err("%s: Error: error during creation of file manager\n", argv[0]);
	}
	// Initialize the parameter list type manager
	param_list_tm_t *param_tm = param_list_tm_create();
	if (param_tm == NULL) {
		fatal_err("%s: Error: error during creation of parameter list type manager\n", argv[0]);
	}
	// Initialize the psd_filter type manager
	psd_filter_tm_t *filtermanager = psd_filter_tm_create();
	if (filtermanager == NULL) {
		fatal_err("%s: Error: error during creation of filter type manager\n", argv[0]);
	}
	// Initialize the psd_trigger type manager
	psd_trigger_tm_t *triggermanager = psd_trigger_tm_create();
	if (triggermanager == NULL) {
		fatal_err("%s: Error: error during creation of trigger type manager\n", argv[0]);
	}
	// Initialize the psd_calc type manager
	psd_calc_tm_t *calcmanager = psd_calc_tm_create();
	if (calcmanager == NULL) {
		fatal_err("%s: Error: error during creation of calculation type manager\n", argv[0]);
	}
	
	
	/***** Build the current data folder path *****/
	
	// Get the current working directory
	char cwd[PATH_MAX];
	getcwd(cwd, sizeof(cwd));
	if (verbose_flag) {
		fprintf(stderr, "%s: current working directory is: %s\n", argv[0], cwd);
	}
	
	// Build the data directory string
	char *datafolder;
	if (opt_dir_flag) {
		asprintf(&datafolder, "%s/%s", cwd, basename(opt_dir_name));
		DIR *testdir;
		if ((testdir = opendir(datafolder)) == NULL) {
			fatal_err("%s: Error: directory '%s' does not exist\n", argv[0], opt_dir_name);
		}
		closedir(testdir);
		
	} else {
		asprintf(&datafolder, "%s", cwd);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: data directory is: %s\n", argv[0], datafolder);
	}
	
	
	/***** Build a range structure from the data range json file *****/
	
	// Build the path for the data range file
	char *datarange_path;
	if (datarange_filename_flag) {
		asprintf(&datarange_path, "%s/%s", cwd, datarange_filename);
	} else {
		asprintf(&datarange_path, "%s/%s", datafolder, datarange_filename);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: data range file path is: %s\n", argv[0], datarange_path);
	}
	
	// Create a range structure from the json file
	int datarange_err;
	struct psd_datarange_t range = psd_datarange_json_build_via_param_list(param_tm, filemanager, datarange_path, NULL, &datarange_err);
	free(datarange_path);
	switch (datarange_err) {
		case 0:
			break;
		case -2: {
			fatal_err("%s: Error: data range file '%s' does not exist\n", argv[0], datarange_filename);
		}
		case -3: {
			fatal_err("%s: Error encountered while parsing data range file: '%s'\n", argv[0], datarange_filename);
		}
		default:
			fatal_err("%s: Error encountered during creation of data range structure", argv[0]);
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
		fprintf(stderr, "%s: filter procedure file path is: %s\n", argv[0], filter_proc_path);
	}
	
	// Open the filter procedure file
	fm_fileref_t *filter_proc_ref = fm_manager_create_fileref_active(filemanager, filter_proc_path, FM_FILE_READ);
	if (filter_proc_ref == NULL) {
		fatal_err("%s: Error: filter procedure file '%s' does not exist\n", argv[0], filter_proc_filename);
	}
	
	// Create a parameter list from the contents of the filter procedure file
	param_list_t *filter_proc = param_json_build_list_no_type("Filter Procedure", fm_fileref_stream(filter_proc_ref));
	if (filter_proc == NULL) {
		fatal_err("%s: Error encountered while building filter procedure parameter list from file '%s'\n", argv[0], filter_proc_filename);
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
		fprintf(stderr, "%s: trigger procedure file path is: %s\n", argv[0], trigger_proc_path);
	}
	
	// Open the trigger procedure file
	fm_fileref_t *trigger_proc_ref = fm_manager_create_fileref_active(filemanager, trigger_proc_path, FM_FILE_READ);
	if (trigger_proc_ref == NULL) {
		fatal_err("%s: Error: trigger procedure file '%s' does not exist\n", argv[0], trigger_proc_filename);
	}
	
	// Create a parameter list from the contents of the trigger procedure file
	param_list_t *trigger_proc = param_json_build_list_no_type("Trigger Procedure", fm_fileref_stream(trigger_proc_ref));
	if (trigger_proc == NULL) {
		fatal_err("%s: Error encountered while building trigger procedure parameter list from file '%s'\n", argv[0], trigger_proc_filename);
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
		fprintf(stderr, "%s: calculation procedure file path is: %s\n", argv[0], calc_proc_path);
	}
	
	// Open the calculation procedure file
	fm_fileref_t *calc_proc_ref = fm_manager_create_fileref_active(filemanager, calc_proc_path, FM_FILE_READ);
	if (calc_proc_ref == NULL) {
		fatal_err("%s: Error: calculation procedure file '%s' does not exist\n", argv[0], calc_proc_filename);
	}
	
	// Create a parameter list from the contents of the calculation procedure file
	param_list_t *calc_proc = param_json_build_list_no_type("Calculation Procedure", fm_fileref_stream(calc_proc_ref));
	if (calc_proc == NULL) {
		fatal_err("%s: Error encountered while building calculation procedure parameter list from file '%s'\n", argv[0], calc_proc_filename);
	}
	
	// Cleanup
	free(calc_proc_path);
	
	
	
	
	

	/***** Build the list of data resources *****/
	
	// Search within the data folder to find all of the pulse data files
	if (verbose_flag) {
		fprintf(stderr, "%s: data file basename is: %s\n", argv[0], data_basename);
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
				free(datapath);
				break;
			} else {
				fatal_err("%s: Error: no data file found for the path: %s\n", argv[0], datapath);
			}
		}
		
		// Add the file to the reference list
		fm_reflist_ins_next(datafiles, fm_reflist_last(datafiles), datafile_new);

		// Cleanup
		free(datapath);
	}
	if (verbose_flag) {
		fprintf(stderr, "%s: Number of files in data set is: %zu\n", argv[0], fm_reflist_size(datafiles));
	}
	
	
	/***** Run the analysis for every entry in the datafiles list *****/
	
	fm_reflist_p *position = fm_reflist_first(datafiles);
	
	long error_count = 0;
	long outofrange_count = 0;
	
	do {
		
		// Retrieve the current file reference
		fm_fileref_t *current_ref = fm_reflist_get_fileref(position);
		const char *current_filename = fm_fileref_name(current_ref);
		if (verbose_flag) {
			fprintf(stderr, "%s: processing data file '%s' in '%s'\n", argv[0], current_filename, basename(datafolder));
		}
		
		// Convert the data corresponding to the current file reference to a point list
		point_list_t *current_data = read_hex_to_point_list(fm_fileref_stream(current_ref), range);
		if (current_data == NULL) {
			fatal_err("%s: Error: conversion of hexadecimal data file '%s' failed\n", argv[0], current_filename);
		}
		
		// Create a param list that containes the current point list
		param_list_t *datasources = param_list_create("datasources");
		param_list_set_value(datasources, "current_data", PARAM_VALUE_POINTER, &current_data, sizeof(point_list_t *), free);
		
		// Build a filter call list for the current point list
		psd_filter_call_list_t *current_filter_call_list = psd_filter_tm_build_call_list(filtermanager, filter_proc, datasources);
		if (current_filter_call_list == NULL) {
			fatal_err("%s: Error building filter call list for current data file '%s'\n", argv[0], current_filename);
		}
		
		// Execute the current filter call list
		param_list_t *current_filter_outputs;
		if (psd_filter_call_list_exec(current_filter_call_list, &current_filter_outputs) == NULL) {
			fatal_err("%s: Error executing filter call list for current data file '%s'\n", argv[0], current_filename);
		}
		
		// Build a trigger call list for the current filter outputs
		psd_trigger_call_list_t *current_trigger_call_list = psd_trigger_tm_build_call_list(triggermanager, trigger_proc, current_filter_outputs);
		if (current_trigger_call_list == NULL) {
			fatal_err("%s: Error building trigger call list for current data file '%s'\n", argv[0], current_filename);
		}
		
		// Execute the current trigger call list
		param_list_t *current_trigger_outputs;
		int trigger_exec_result = psd_trigger_call_list_exec(current_trigger_call_list, &current_trigger_outputs);
		if (trigger_exec_result != 0) {
			fatal_err("%s: Error executing trigger call list for current data file '%s'\n", argv[0], current_filename);
		}
		
		// Build a calculation call list for the current trigger outputs
		psd_calc_call_list_t *current_calc_call_list = psd_calc_tm_build_call_list(calcmanager, calc_proc, NULL, current_trigger_outputs);
		if (current_calc_call_list == NULL) {
			fatal_err("%s: Error building calculation call list for current data file '%s'\n", argv[0], current_filename);
		}
		
		// Execute the current calculation call list
		param_list_t *current_calc_outputs;
		double calc_exec_result = psd_calc_call_list_exec(current_calc_call_list, &current_calc_outputs);
		if (isnan(calc_exec_result) != 0) {
			error_count++;
			fprintf(stderr, "%s: Error executing calculation call list for current data file '%s'\n", argv[0], current_filename);
		} else if (isfinite(calc_exec_result) == 0) {
			outofrange_count++;
			fprintf(stderr, "%s: Error: Calculation result for current data file '%s' is out of range\n", argv[0], current_filename);
		} 
		
		// If execution of the calculation call list did not fail, output the results to the command line
		if (isfinite(calc_exec_result)) {
			
			param_list_p *result_pos = param_list_first(current_calc_outputs);
			
			// Print the first entry in the parameter list
			fprintf(stdout, "%.10e", param_get_real(param_list_get_param(result_pos)));
			
			if ((result_pos = param_list_next(result_pos)) == NULL) {
				fprintf(stdout, "\n");
			} else {
				do {
					
					fprintf(stdout, ", %.10e", param_get_real(param_list_get_param(result_pos)));
					
					
				} while ((result_pos = param_list_next(result_pos)));
				fprintf(stdout, "\n");
			}
			
			
			
			
			
		}
		
		
		
		// Cleanup
		point_list_decref(current_data);
		param_list_decref(datasources);
		psd_filter_call_list_decref(current_filter_call_list);
		param_list_decref(current_filter_outputs);
		psd_trigger_call_list_decref(current_trigger_call_list);
		param_list_decref(current_trigger_outputs);
		psd_calc_call_list_decref(current_calc_call_list);
		param_list_decref(current_calc_outputs);
		
	} while ((position = fm_reflist_next(position)));
	
	if (verbose_flag) {
		fprintf(stderr, "%s: Total number of errors: %ld\n", argv[0], error_count);
		fprintf(stderr, "%s: Total number of out of range results: %ld\n", argv[0], outofrange_count);
	}
	
	
	
	
	
	
	
	
	
	
	
	/***** Free all remaining resources *****/
	fm_reflist_decref(datafiles);
	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	psd_filter_tm_decref(filtermanager);
	psd_trigger_tm_decref(triggermanager);
	psd_calc_tm_decref(calcmanager);
	param_list_decref(filter_proc);
	param_list_decref(trigger_proc);
	param_list_decref(calc_proc);
	
	
	
	// This should be repositioned later
	free(datafolder);
	
	
}






