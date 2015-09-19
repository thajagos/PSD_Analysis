#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>

#include "filemanager.h"
#include "parameters.h"
#include "plot.h"

#include "PSD_Analysis.h"

int main(int argc, char **argv) {
	
	// Initialize the file manager object
	fm_manager_t *filemanager = fm_manager_create();
	
	// Initialize the parameter list type manager
	param_list_tm_t *param_tm = param_list_tm_create();
	
	// Define the parameter list types
	define_json_param_types(param_tm);
	
	param_list_tm_define_type(param_tm, "Acquisition Settings File", "Acquisition Settings", PARAM_VALUE_LIST, "Acquisition Settings", "Block Data Settings", PARAM_VALUE_LIST, "Block Data Settings", "Channel Info", PARAM_VALUE_LIST, "Channel Info", "Interpolation Settings", PARAM_VALUE_LIST, "Interpolation Settings", NULL);
	
	param_list_type_print_kvps(param_list_tm_search(param_tm, "Acquisition Settings File"), stdout);
	
	// Get the current working directory
	char cwd[4096];
	getcwd(cwd, sizeof(cwd));
	printf("Current working directory is: %s\n", cwd);
	
	// Build the data directory string
	char *datadir = "testdata";
	char *datafolder;
	asprintf(&datafolder, "%s/%s", cwd, datadir);
	printf("Data directory is: %s\n", datafolder);
	
	// Build the path for the acquisition settings json text file
	char *settings_filename = "AcquisitionSettings.txt";
	char *settings_path;
	asprintf(&settings_path, "%s/%s", datafolder, settings_filename);
	printf("Acquisition Settings file path is: %s\n", settings_path);
	
	// Open the acquisition settings file
	fm_fileref_t *settings_file = fm_manager_create_fileref_active(filemanager, settings_path, FM_FILE_READ);
	free(settings_path);
	
	// Create a parameter list from the json file
	param_list_t *settings = param_json_build_list_for_type(param_tm, "Acquisition Settings File", fm_fileref_stream(settings_file));
	param_list_print_values(settings, stdout);
	
	// Build the path for the first data bundle file
	char *bundle_filename = "DataBundle1.txt";
	char *bundle_path;
	asprintf(&bundle_path, "%s/%s", datafolder, bundle_filename);
	printf("Bundle file path is %s\n", bundle_path);
	
	// Open the bundle file
	fm_fileref_t *bundle_file = fm_manager_create_fileref_active(filemanager, bundle_path, FM_FILE_READ);
	free(bundle_path);
	
	// Create & print a bundle object
	psd_databundle_t *bundle = psd_databundle_create(fm_fileref_stream(bundle_file));
	if (bundle == NULL) {
		printf("Error creating bundle!\n");
	}
	psd_databundle_print(bundle, stdout);
	
	const char *hexdata = psd_databundle_get_hexdata(bundle, 0);
	if (hexdata != NULL) {
		printf("%s\n", hexdata);
	} else {
		printf("Error retrivening hexdata from bundle!\n");
	}
	
	// Create a point list from the first entry in the data bundle
	param_list_t *channel_info = param_list_get_list(settings, "Channel Info");
	double range = convert_range_string_to_double(param_list_get_string(channel_info, "Range"));
	double analog_offset = param_list_get_real(channel_info, "Analog Offset") * convert_voltage_unit_string_to_double(param_list_get_string(channel_info, "Offset Unit"));
	int16_t adc_max;
	convert_resolution_string_to_adc_max(param_list_get_string(param_list_get_list(settings, "Acquisition Settings"), "Resolution"), &adc_max);
	point_list_t *pulse = psd_databundle_convert_hexdata_to_point_list(bundle, 0, " ", range, analog_offset, adc_max, 1e-9, 1e-3);
	printf("Size of new point list is: %zu\n", point_list_size(pulse));
	
	psd_databundle_decref(bundle);
	
	
	point_list_plot_t *plot = point_list_plot_create(pulse);
	point_list_plot_refresh(plot);
	point_list_plot_decref(plot);
	
	
	point_list_decref(pulse);
	
	// Cleanup
	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	free(datafolder);
	param_list_decref(settings);
	
}


/*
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
	
	// Initialize the psd_filter type manager
	psd_filter_tm_t *filtermanager = psd_filter_tm_create();
	if (filtermanager == NULL) {
		printf("FATAL ERROR: Filter manager failed to be created!\n");
		exit(1);
	}
	
	// Initialize the psd_trigger type manager
	psd_trigger_tm_t *triggermanager = psd_trigger_tm_create();
	if (triggermanager == NULL) {
		printf("FATAL ERROR: Trigger manager failed to be created!\n");
		exit(1);
	}
	
	// Initialize the psd_calc type manager
	psd_calc_tm_t *calcmanager = psd_calc_tm_create();
	if (calcmanager == NULL) {
		printf("FATAL ERROR: Calculation manager failed to be created!\n");
		exit(1);
	}
	
	// Get the current working directory
	char cwd[4096];
	getcwd(cwd, sizeof(cwd));
	printf("Current working directory is: %s\n", cwd);
	
	// Build the data directory string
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
		//fm_fileref_incref(newfile);
		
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
	struct psd_datarange_t range = psd_datarange_json_build_via_param_list(param_tm, filemanager, datarange_path, &datarange_param, NULL);
	free(datarange_path);
	param_list_decref(datarange_param);
	
	// Convert the first file in the reference list to a point list
	fm_fileref_t *first = fm_reflist_get_fileref(fm_reflist_first(fileref_list));
	point_list_t *data1 = read_hex_to_point_list(fm_fileref_stream(first), range);
	printf("Size of new point list is: %zu\n", point_list_size(data1));
	
	// Create a param list that contains this point list
	param_list_t *datasources = param_list_create("datasources");
	param_list_set_value(datasources, "data0", PARAM_VALUE_OBJECT, data1, sizeof(point_list_t *), point_list_decref_void);
	printf("Size of datasources is: %zu\n", param_list_size(datasources));
	param_list_print_values(datasources, stdout);
	
	// Load and parse a procedure file for the filter call list
	char *procedure_filename = "procedure_example.txt";
	char *procedure_path;
	asprintf(&procedure_path, "%s/%s", cwd, procedure_filename);
	printf("Procedure path is: %s\n", procedure_path);
	param_list_t *procedure = param_json_build_list_no_type("Procedure", fm_fileref_stream(fm_manager_create_fileref_active(filemanager, procedure_path, FM_FILE_READ)));
	free(procedure_path);
	
	// Build a filter call list based on the loaded procedure
	psd_filter_call_list_t *call_list = psd_filter_tm_build_call_list(filtermanager, procedure, datasources);
	if (call_list) {
		printf("Filter call list succesfully built!\n");
	} else {
		printf("Error building filter call list!\n");
	}
	
	// Execute the filter call list
	param_list_t *output_params;
	point_list_t *processed = point_list_incref(psd_filter_call_list_exec(call_list, &output_params));
	//point_list_t *processed = point_list_incref((point_list_t *) param_list_get_pointer(datasources, "data0"));
	if (processed) {
		printf("Filter call list sucessfully executed!\n");
		//psd_filter_call_list_print_calls(call_list, stdout);
		//printf("Size of output_params is: %zu\n", param_list_size(output_params));
		//printf("Value of call_list->output_keys is:\n");
		//param_list_type_print_kvps(psd_filter_call_list_get_output_keys(call_list), stdout);
	} else {
		printf("Error executing filter call list!\n");
	}
	
	// Load and parse a procedure file for the trigger call list
	char *trigger_filename = "trigger_example.txt";
	char *trigger_path;
	asprintf(&trigger_path, "%s/%s", cwd, trigger_filename);
	printf("Trigger path is: %s\n", trigger_path);
	param_list_t *trigger_proc = param_json_build_list_no_type("Trigger Procedure", fm_fileref_stream(fm_manager_create_fileref_active(filemanager, trigger_path, FM_FILE_READ)));
	free(trigger_path);
	
	// Build a trigger call list based on the loaded procedure
	psd_trigger_call_list_t *trig_call_list = psd_trigger_tm_build_call_list(triggermanager, trigger_proc, output_params);
	if (trig_call_list) {
		printf("Trigger call list succesfully built!\n");
	} else {
		printf("Error building trigger call list!\n");
	}
	
	// Execute the trigger call list
	param_list_t *trig_output_params;
	int trig_result = psd_trigger_call_list_exec(trig_call_list, &trig_output_params);
	if (trig_result == 0) {
		printf("Trigger call list sucessfully executed!\n");
		psd_trigger_call_list_print_calls(trig_call_list, stdout);
		//printf("Size of trig_output_params is: %zu\n", param_list_size(trig_output_params));
		//printf("Value of trig_call_list->output_keys is:\n");
		//param_list_type_print_kvps(psd_trigger_call_list_get_output_keys(trig_call_list), stdout);
	} else {
		printf("Error executing trigger call list!\n");
	}
	
 	// Load and parse a procedure file for the calculation call list
	char *calc_filename = "calculation_example.txt";
	char *calc_path;
	asprintf(&calc_path, "%s/%s", cwd, calc_filename);
	printf("Calculation path is: %s\n", calc_path);
	param_list_t *calc_proc = param_json_build_list_no_type("Calculation Procedure", fm_fileref_stream(fm_manager_create_fileref_active(filemanager, calc_path, FM_FILE_READ)));
	free(calc_path);
	
	// Build a parameter list for the value inputs
	param_list_t *value_inputs = param_list_create("Value Inputs");
	double value1 = 1.0;
	double value2 = 2.0;
	param_list_set_value(value_inputs, "value1", PARAM_VALUE_REAL, &value1, sizeof(double), free);
	param_list_set_value(value_inputs, "value2", PARAM_VALUE_REAL, &value2, sizeof(double), free);
	
	// Build a calculation call list based on the loaded procedure
	psd_calc_call_list_t *calc_call_list = psd_calc_tm_build_call_list(calcmanager, calc_proc, value_inputs, trig_output_params);
	if (calc_call_list) {
		printf("Calculation call list succesfully built!\n");
	} else {
		printf("Error building calculation call list!\n");
	}
	
	// Execute the calc call list
	param_list_t *calc_output_params;
	double calc_result = psd_calc_call_list_exec(calc_call_list, &calc_output_params);
	if (isnan(calc_result) == 0) {
		printf("Calculation call list sucessfully executed!\n");
		printf("Value of calc_result is: %.10e\n", calc_result);
		//psd_calc_call_list_print_calls(calc_call_list, stdout);
		//printf("Size of calc_output_params is: %zu\n", param_list_size(calc_output_params));
		//printf("Value of calc_call_list->output_keys is:\n");
		//param_list_type_print_kvps(psd_calc_call_list_get_output_keys(calc_call_list), stdout);
	} else {
		printf("Error executing calculation call list!\n");
	}
	
	
	
	
	point_list_t *output1 = (point_list_t *) param_list_get_object(output_params, "step_4_out", NULL);
	
	// Plot the point list
	//point_list_plot_t *plot = point_list_plot_create(data1);
	//point_list_plot_t *plot = point_list_plot_create(processed);
	point_list_plot_t *plot = point_list_plot_create(output1);
	point_list_p *crosshair = param_list_get_pointer(trig_output_params, "baseline_end", NULL);
	point_list_plot_draw_crosshair(plot, point_list_get_point_x(crosshair), point_list_get_point_y(crosshair), 0.025);
	point_list_plot_refresh(plot);
	point_list_plot_decref(plot);
	
	
	
	// Cleanup
 	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	psd_filter_tm_decref(filtermanager);
	psd_trigger_tm_decref(triggermanager);
	psd_calc_tm_decref(calcmanager);
	fm_reflist_decref(fileref_list);
	point_list_decref(processed);
	param_list_decref(datasources);
	param_list_decref(procedure);
	param_list_decref(trigger_proc);
	param_list_decref(calc_proc);
	param_list_decref(value_inputs);
	psd_filter_call_list_decref(call_list);
	psd_trigger_call_list_decref(trig_call_list);
	psd_calc_call_list_decref(calc_call_list);
	param_list_decref(output_params);
	param_list_decref(trig_output_params);
	param_list_decref(calc_output_params);
	free(datafolder);
	
	return 0;
}*/