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
	
	// Declare option values
	char *opt_dir_name;
	
	// Declare default values that may be overidden by a command line option
	char *data_basename = "data";
	long datafile_startindex = 1;
	long datafile_endindex = LONG_MAX;
	char *datafile_extension = ".txt";
	
	// Initialize long options
	static struct option long_options[] = {
		{"verbose", no_argument, &verbose_flag, 1},
		{"data-directory", required_argument, NULL, 'd'},
		{"data-name", required_argument, NULL, 'n'},
		{"data-start", required_argument, NULL, 's'},
		{"data-end", required_argument, NULL, 'e'},
		{"data-extension", required_argument, NULL, 'x'},
		{0, 0, 0, 0}
	};
	
	int c, error = 0;
	int option_index = 0;
	while ((c = getopt_long(argc, argv, "vd:n:s:e:x:", long_options, &option_index)) != -1) {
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
			}
			case '?':
				error = -1;
				break;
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
	

	/***** Build the list of data resources *****/
	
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
	
	
	/***** Build a range structure from the data range json file *****/
	
	
	
	
	
	
	
	/***** Free all remaining resources *****/
	fm_reflist_decref(datafiles);
	fm_manager_decref(filemanager);
	param_list_tm_decref(param_tm);
	psd_filter_tm_decref(filtermanager);
	psd_trigger_tm_decref(triggermanager);
	psd_calc_tm_decref(calcmanager);
	
	
	
	// This should be repositioned later
	free(datafolder);
	
	
}






