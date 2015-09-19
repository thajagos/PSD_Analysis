#define _GNU_SOURCE

#include <dirent.h>
#include <errno.h>
#include <getopt.h>
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>

#include "PSD_Analysis.h"

#include "filemanager.h"
#include "parameters.h"
#include "plot.h"


/***** Declare global variables *****/

// Initialize option flags
static int opt_dir_flag = 0;
static int bundle_endindex_flag = 0;
static int settings_filename_flag = 0;
static int filter_proc_filename_flag = 0;
static int trigger_proc_filename_flag = 0;
static int calc_proc_filename_flag = 0;
static int preview_flag = 0;
static int enable_visuals = 1;

// Declare option values
static char *opt_dir_name;
static long preview_index = 0;

// Declare default values that may be overidden by a command line option
static unsigned long verbose_level = 0;
static char *bundle_basename = "DataBundle";
static long bundle_startindex = 1;
static long bundle_endindex = LONG_MAX;
static char *bundle_extension = ".txt";
static char *settings_filename = "AcquisitionSettings.txt";
static char *filter_proc_filename = "proc_filter.txt";
static char *filter_proc_basename = "current_data";
static char *trigger_proc_filename = "proc_trigger.txt";
static char *calc_proc_filename = "proc_calc.txt";
static char *data_delim = " ";
static double output_t_unit = 1.0;
static double output_v_unit = 1.0;
static size_t preview_bundle_subindex = 0;

// Declare global manager object variables
static fm_manager_t *filemanager;
static param_list_tm_t *param_tm;
static psd_filter_tm_t *filtermanager;
static psd_trigger_tm_t *triggermanager;
static psd_calc_tm_t *calcmanager;

// Declare global pathname variables
static char cwd[PATH_MAX];
static char *datafolder;

// Declare global data processing variables
static param_list_t *acq_settings;
static double voltage_range;
static double analog_offset;
static int16_t adc_max;

// Declare global procedure parameter lists
static param_list_t *filter_proc;
static param_list_t *trigger_proc;
static param_list_t *calc_proc;

// Declare miscellaneous global variables
static char *app_name;


/***** Declare appilcation level functions *****/


void define_acquisition_settings();

void read_acquisition_settings_file();

double process_data(long data_filenum, param_list_t *datasources, param_list_t **filter_outputs, param_list_t **trigger_outputs, param_list_t **calc_outputs);

void preview_single_pulse();

void run_single_channel();

void print_calc_outputs(long bundle_num, size_t bundle_subindex, param_list_t *outputs);

void fatal_err(const char *format, ...);

void cleanup_and_exit();


/***** Main Application *****/

int main(int argc, char **argv) {
	
	/***** Parse the command line options *****/
	app_name = argv[0];
	
	// Initialize long options
	static struct option long_options[] = {
		{"verbose-level=", required_argument, NULL, 'v'},
		{"bundle-directory=", required_argument, NULL, 'd'},
		{"bundle-name=", required_argument, NULL, 'n'},
		{"bundle-start=", required_argument, NULL, 's'},
		{"bundle-end=", required_argument, NULL, 'e'},
		{"bundle-extension=", required_argument, NULL, 'x'},
		{"filter-procedure=", required_argument, NULL, 'f'},
		{"trigger-procedure=", required_argument, NULL, 't'},
		{"calc-procedure=", required_argument, NULL, 'c'},
		{"preview=", required_argument, NULL, 'p'},
		// The options below have no equivalent short option
		{"disable-visuals", no_argument, &enable_visuals, 0},
		{"filter-proc-basename=", required_argument, NULL, CHAR_MAX + 1},
		{"time-unit=", required_argument, NULL, CHAR_MAX + 2},
		{"voltage-unit=", required_argument, NULL, CHAR_MAX + 3},
		{"preview-subindex=", required_argument, NULL, CHAR_MAX + 4},
		{0, 0, 0, 0}
	};
	
	int c, error = 0;
	int option_index = 0;
	while ((c = getopt_long(argc, argv, "v:d:n:s:e:x:f:t:c:p:", long_options, &option_index)) != -1) {
		switch (c) {
			case 'v': {
				errno = 0;
				char *endptr;
				long test_level = strtol(optarg, &endptr, 10);
				if (*endptr != '\0') {
					fatal_err("%s: Error: invalid value of verbose level\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of verbose level is out of range\n", app_name);
				}
				if (test_level < 0) {
					verbose_level = 0;
				} else {
					verbose_level = test_level;
				}
				break;
			}
			case 'd': {
				opt_dir_flag = 1;
				opt_dir_name = optarg;
				break;
			}
			case 'n': {
				bundle_basename = optarg;
				break;
			}
			case 's': {
				// Convert the string argument
				errno = 0;
				char *endptr;
				bundle_startindex = strtol(optarg, &endptr, 10);
				if (*endptr != '\0') {
					fatal_err("%s: Error: invalid value of start index\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of start index is out of range\n", app_name);
				}
				break;
			}
			case 'e': {
				bundle_endindex_flag = 1;
				// Convert the string argument
				errno = 0;
				char *endptr;
				bundle_endindex = strtol(optarg, &endptr, 10);
				if (*endptr != '\0') {
					fatal_err("%s: Error: invalid value of end index\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of end index is out of range\n", app_name);
				}
				break;
			}
			case 'x': {
				bundle_extension = optarg;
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
				preview_index = strtoul(optarg, &indexptr, 10);
				if (*indexptr != '\0') {
					fatal_err("%s: Error: invalid value of preview index\n", app_name);
				} else if (errno != 0) {
					fatal_err("%s: Error: value of preview index is out of range\n", app_name);
				}
				break;
			}
			case CHAR_MAX + 1: {
				filter_proc_basename = optarg;
				break;
			}
			case CHAR_MAX + 2: {
				output_t_unit = convert_time_unit_string_to_double(optarg);
				if (output_t_unit == NAN) {
					fatal_err("%s: Error: Invalid value of time unit\n");
				}
				break;
			}
			case CHAR_MAX + 3: {
				output_v_unit = convert_voltage_unit_string_to_double(optarg);
				if (output_t_unit == NAN) {
					fatal_err("%s: Error: Invalid value of voltage unit\n");
				}
				break;
			}
			case CHAR_MAX + 4: {
				// Convert the string argument
				errno = 0;
				char *endptr;
				long subindex_test = strtol(optarg, &endptr, 10);
				if (*endptr != '\0') {
					fatal_err("%s: Error: invalid value of end index\n", app_name);
				} else if (subindex_test < 0 || preview_bundle_subindex > SIZE_MAX) {
					fatal_err("%s: Error: value of end index is out of range\n", app_name);
				}
				preview_bundle_subindex = subindex_test;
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
		if (verbose_level) {
			fprintf(stderr, "%s: command line options(s) succesfully parsed\n", app_name);
		}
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
	if (verbose_level) {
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
	if (verbose_level) {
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
	if (verbose_level) {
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
	if (verbose_level) {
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
	if (verbose_level) {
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
	} else {
		run_single_channel();
	}
	
	
	
	
	
	
	
	
}



/**** Define Application Level Functions *****/

void define_acquisition_settings() {
	
	// Define the parameter list types
	define_json_param_types(param_tm);
	
	param_list_tm_define_type(param_tm, "Acquisition Settings File", "Acquisition Settings", PARAM_VALUE_LIST, "Acquisition Settings", "Block Data Settings", PARAM_VALUE_LIST, "Block Data Settings", "Channel Info", PARAM_VALUE_LIST, "Channel Info", "Interpolation Settings", PARAM_VALUE_LIST, "Interpolation Settings", NULL);
}

void read_acquisition_settings_file() {
	
	// Build the path for the acquisition settings file
	char *settings_path;
	if (settings_filename_flag) {
		asprintf(&settings_path, "%s/%s", cwd, settings_filename);
	} else {
		asprintf(&settings_path, "%s/%s", datafolder, settings_filename);
	}
	if (verbose_level) {
		fprintf(stderr, "%s: acquisition settings file path is: %s\n", app_name, settings_path);
	}
	
	// Open the acquisition settings file
	fm_fileref_t *settings_file = fm_manager_create_fileref_active(filemanager, settings_path, FM_FILE_READ);
	if (settings_file == NULL) {
		fatal_err("%s: Error: acquisition settings file '%s' does not exist\n", app_name, settings_filename);
	}
	free(settings_path);
	
	// Create the settings parameter list
	acq_settings = param_json_build_list_for_type(param_tm, "Acquisition Settings File", fm_fileref_stream(settings_file));
	if (acq_settings == NULL) {
		fatal_err("%s: Error parsing acquisition settings file\n", app_name);
	}
	
	// Extract the data processing parameters from the settings list
	param_list_t *channel_info = param_list_get_list(acq_settings, "Channel Info");
	
	voltage_range = convert_range_string_to_double(param_list_get_string(channel_info, "Range"));
	if (voltage_range == NAN) {
		fatal_err("%s: Error retrieving value of \"Range\" from acquisition settings file\n", app_name);
	}
	if (verbose_level) {
		fprintf(stderr, "%s: voltage range is: ±%.2f V\n", app_name, voltage_range);
	}
	
	analog_offset = param_list_get_real(channel_info, "Analog Offset") * convert_voltage_unit_string_to_double(param_list_get_string(channel_info, "Offset Unit"));
	if (analog_offset == NAN) {
		fatal_err("%s: Error retrieving value of \"Analog Offset\" from acquisition settings file\n", app_name);
	}
	if (verbose_level) {
		fprintf(stderr, "%s: analog offset is: %.3f V\n", app_name, analog_offset);
	}
	
	if (convert_resolution_string_to_adc_max(param_list_get_string(param_list_get_list(acq_settings, "Acquisition Settings"), "Resolution"), &adc_max) == -1) {
		fatal_err("%s: Error: invalid value of \"Resolution\" found in acquisition settings file\n", app_name);
	}
	if (verbose_level) {
		fprintf(stderr, "%s: ADC max value is: %d\n", app_name, adc_max);
	}	
}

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

void print_calc_outputs(long bundle_num, size_t bundle_subindex, param_list_t *outputs) {
	
	static size_t call_count = 0;
	
	param_list_p *result_pos = param_list_first(outputs);
	
	// If this is the first time that the function has been called, print the names of each result
	if (call_count++ == 0) {
		
		fprintf(stdout, "Bundle, Subindex, %s", param_key(param_list_get_param(result_pos)));
		if ((result_pos = param_list_next(result_pos)) != NULL) {
			do {
				fprintf(stdout, ", %s", param_key(param_list_get_param(result_pos)));
				
			} while ((result_pos = param_list_next(result_pos)));
			fprintf(stdout, "\n");
		}
		
		result_pos = param_list_first(outputs);
	}
	
	// Print the first entry in the parameter list
	fprintf(stdout, "%ld, %zu, %.10e", bundle_num, bundle_subindex, param_get_real(param_list_get_param(result_pos)));
	
	if ((result_pos = param_list_next(result_pos)) == NULL) {
		fprintf(stdout, "\n");
	} else {
		do {
			fprintf(stdout, ", %.10e", param_get_real(param_list_get_param(result_pos)));
			
		} while ((result_pos = param_list_next(result_pos)));
		fprintf(stdout, "\n");
	}
}

void preview_single_pulse() {
	
	if (verbose_level) {
		printf("%s: PREVIEW MODE ACTIVATED\n", app_name);
	}
	
	// Define & read the acquisition settings file
	define_acquisition_settings();
	read_acquisition_settings_file();
	
	/***** Create the datasources parameter list *****/
	
	param_list_t *datasources = param_list_create("Datasources");
	param_list_t *preview_filter_outputs;
	param_list_t *preview_trigger_outputs;
	param_list_t *preview_calc_outputs;
	double preview_calc_result;
	
	// Build the file name of the preview bundle
	char *bundlepath;
	asprintf(&bundlepath, "%s/%s%ld%s", datafolder, bundle_basename, preview_index, bundle_extension);
	if (verbose_level) {
		fprintf(stderr, "%s: bundle file path is: %s\n", app_name, bundlepath);
	}
	
	// Create a file reference
	fm_fileref_t *bundlefile = fm_manager_create_fileref_active(filemanager, bundlepath, FM_FILE_READ);
	if (bundlefile == NULL) {
		fatal_err("%s: Error: no bundle file found for the path: %s\n", app_name, bundlepath);
	}
	free(bundlepath);
	const char *bundle_filename = fm_fileref_name(bundlefile);
	
	// Create a psd_databundle object from the bundlefile reference & check that it has at least one entry
	psd_databundle_t *bundle = psd_databundle_create(fm_fileref_stream(bundlefile));
	if (bundle == NULL) {
		fatal_err("%s: Error: building of a psd_databundle_t object failed for bundle file '%s'\n", app_name, bundle_filename);
	}
	if (psd_databundle_size(bundle) == 0) {
		fatal_err("%s: Error: size of bundle data in file '%s' is zero\n", app_name, bundle_filename);
	}
	
	// Create a point list from the first entry found in the bundle & add it to the datasources list
	point_list_t *point_data = psd_databundle_convert_hexdata_to_point_list(bundle, preview_bundle_subindex, data_delim, voltage_range, analog_offset, adc_max, output_t_unit, output_v_unit);
	if (point_data == NULL) {
		fatal_err("%s: Error: conversion of hexadecimal data in file '%s' failed\n", app_name, bundle_filename);
	}
	param_list_set_value(datasources, "current_data", PARAM_VALUE_OBJECT, point_data, sizeof(point_list_t *), point_list_decref_void);
	
	// Run the analysis on the data
	preview_calc_result = process_data(preview_index, datasources, &preview_filter_outputs, &preview_trigger_outputs, &preview_calc_outputs);
	if (isnan(preview_calc_result) != 0) {
		fprintf(stderr, "%s: Error executing calculation call list for current data file '%s'\n", app_name, bundle_filename);
	} else if (isfinite(preview_calc_result) == 0) {
		fprintf(stderr, "%s: Error: Calculation result for current data file '%s' is out of range\n", app_name, bundle_filename);
	}
	
	// If execution of the calculation call list did not fail, output the results to the command line
	if (isfinite(preview_calc_result)) {
		print_calc_outputs(preview_index, preview_bundle_subindex, preview_calc_outputs);
	}
	
	if (enable_visuals) {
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
	}
	
	
	// Cleanup
	psd_databundle_decref(bundle);
	param_list_decref(preview_filter_outputs);
	param_list_decref(preview_trigger_outputs);
	param_list_decref(preview_calc_outputs);
	param_list_decref(datasources);
	
	if(enable_visuals) {
		point_list_plot_end();
	}
	
	cleanup_and_exit();
}

void run_single_channel() {
	
	// Define & read the acquisition settings file
	define_acquisition_settings();
	read_acquisition_settings_file();
	
	/***** Build the list of data resources *****/
	
	// Search within the data folder to find all of the bundle files
	if (verbose_level) {
		fprintf(stderr, "%s: bundle file basename is: %s\n", app_name, bundle_basename);
	}
	
	fm_reflist_t *bundlefiles = fm_reflist_create();
	
	for (long i = bundle_startindex; i <= bundle_endindex; i++) {
		
		// Build the file name
		char *bundlepath;
		asprintf(&bundlepath, "%s/%s%ld%s", datafolder, bundle_basename, i, bundle_extension);
		
		// Create the file reference
		fm_fileref_t *bundlefile_new = fm_manager_create_fileref_active(filemanager, bundlepath, FM_FILE_READ);
		if (bundlefile_new == NULL) {
			
			// Handle the bundle file not being found
			if (bundle_endindex_flag == 0 && i != bundle_startindex) {
				// This is the default behavior where no end index is specified
				if (verbose_level) {
					fprintf(stderr, "%s: No file found for the path: %s; ending search\n", app_name, bundlepath);
				}
				free(bundlepath);
				break;
				
			} else {
				fatal_err("%s: Error: no data file found for the path: %s\n", app_name, bundlepath);
			}
		}
		
		// Add the file to the reference list
		fm_reflist_ins_next(bundlefiles, fm_reflist_last(bundlefiles), bundlefile_new);
		
		// Cleanup
		free(bundlepath);
	}
	if (verbose_level) {
		fprintf(stderr, "%s: Number of bundle files in data set is: %zu\n", app_name, fm_reflist_size(bundlefiles));
	}
	
	/***** Run the analysis for every bundle in the bundlefiles list *****/
	
	fm_reflist_p *position = fm_reflist_first(bundlefiles);
	
	long error_count = 0;
	long outofrange_count = 0;
	long bundle_index = bundle_startindex;
	
	do {
		
		// Retrieve the current file reference
		fm_fileref_t *current_ref = fm_reflist_get_fileref(position);
		const char *current_bundlename = fm_fileref_name(current_ref);
		if (verbose_level) {
			fprintf(stderr, "%s: processing bundle file '%s' in '%s'\n", app_name, current_bundlename, basename(datafolder));
		}
		
		// Create a psd_databundle object from the bundlefile reference
		psd_databundle_t *current_bundle = psd_databundle_create(fm_fileref_stream(current_ref));
		if (current_bundle == NULL) {
			fatal_err("%s: Error: building of a psd_databundle_t object failed for bundle file '%s'\n", app_name, current_bundlename);
		}
		
		// Run an analysis for each entry found within the current bundle
		for (size_t i = 0; i < psd_databundle_size(current_bundle); i++) {
			
			if (verbose_level > 1) {
				fprintf(stderr, "%s: processing bundle entry '%zu' in '%s'\n", app_name, i, current_bundlename);
			}
			
			// Create a point list for the current bundle entry
			point_list_t *point_data = psd_databundle_convert_hexdata_to_point_list(current_bundle, i, data_delim, voltage_range, analog_offset, adc_max, output_t_unit, output_v_unit);
			if (point_data == NULL) {
				fatal_err("%s: Error: conversion of hexadecimal at subindex '%zu' in data in file '%s' failed\n", app_name, i, current_bundlename);
			}
			
			// Create a param list that contains the current point list
			param_list_t *datasources = param_list_create("datasources");
			param_list_set_value(datasources, "current_data", PARAM_VALUE_OBJECT, point_data, sizeof(point_list_t *), point_list_decref_void);
			
			// Run the analyis on the current data
			param_list_t *current_filter_outputs;
			param_list_t *current_trigger_outputs;
			param_list_t *current_calc_outputs;
			double calc_exec_result = process_data(bundle_index, datasources, &current_filter_outputs, &current_trigger_outputs, &current_calc_outputs);
			if (isnan(calc_exec_result) != 0) {
				error_count++;
				if (verbose_level > 1) {
					fprintf(stderr, "%s: Error executing calculation call list for current data file '%s'\n", app_name, current_bundlename);
				}
			} else if (isfinite(calc_exec_result) == 0) {
				outofrange_count++;
				if (verbose_level > 1) {
					fprintf(stderr, "%s: Error: Calculation result for current data file '%s' is out of range\n", app_name, current_bundlename);
				}
			}
			
			// If execution of the calculation call list did not fail, output the results to the command line
			if (isfinite(calc_exec_result)) {
				print_calc_outputs(bundle_index, i, current_calc_outputs);
			}
			
			// Cleanup
			param_list_decref(datasources);
			param_list_decref(current_filter_outputs);
			param_list_decref(current_trigger_outputs);
			param_list_decref(current_calc_outputs);
			
		}

		// Cleanup
		psd_databundle_decref(current_bundle);
		
		// Update the bundle index
		bundle_index++;
		
	} while ((position = fm_reflist_next(position)));
	
	if (verbose_level) {
		fprintf(stderr, "%s: Total number of errors: %ld\n", app_name, error_count);
		fprintf(stderr, "%s: Total number of out of range results: %ld\n", app_name, outofrange_count);
	}
	
	
	/***** Free all remaining resources *****/
	fm_reflist_decref(bundlefiles);
	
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
	
	// Free the global manager objects
	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	psd_filter_tm_decref(filtermanager);
	psd_trigger_tm_decref(triggermanager);
	psd_calc_tm_decref(calcmanager);
	
	// Free global path variables
	free(datafolder);
	
	// Free the acquisition settings parameter list
	param_list_decref(acq_settings);
	
	// Free global procedure parameter lists
	param_list_decref(filter_proc);
	param_list_decref(trigger_proc);
	param_list_decref(calc_proc);
	
	
	exit(EXIT_SUCCESS);
}
