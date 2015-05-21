#include <stdio.h>

#include "csv_file.h"
#include "math.h"	// NEEDED FOR powerfunc DEFINITION
#include "plot.h"
#include "PSD_Analysis.h"
#include "pulse.h"

double powerfunc(double x, size_t n, va_list ap) {
	// Get the power parameter from the variable argument list
	double power1 = va_arg(ap, double);
	double power2 = va_arg(ap, double);
	
	return pow(x, power1) + pow(x, power2);
}

double expfunc(double x, size_t n, va_list ap) {
	// Get the coefficient parameter from the variable argument list
	double lincoeff = va_arg(ap, double);
	double expcoeff = va_arg(ap, double);
	
	return lincoeff * exp(expcoeff * x);
}

int main(int argc, char **argv) {
	
	// Open csv file for pulse data
	point_list_t *pulse = load_badpulse_csv_to_point_list("PR1_001.csv", ",");
	if (pulse == NULL) {
		printf("Load failure\n");
		return EXIT_FAILURE;
	}
	
	// Apply n moving averages to pulse
	for (int i = 0, n = 3; i < n; i++) {
		pulse_moving_window_average(pulse, 5);
	}
	
	/*
	// Output processed pulse data to stdout
	csv_file_t *output = point_list_to_csv(pulse);
	csv_file_dumpf(output, stdout);
	*/
	
	// Create plot for pulse
	point_list_plot_t *pulse_plot = point_list_plot_create(pulse);
	//point_list_plot_set_xmargin(pulse_plot, 0.05);
	point_list_plot_set_ymargin(pulse_plot, 0.05);
	point_list_plot_refresh(pulse_plot);
	
	// Process trigger for pulse
	pulse_trig_t *trigger;
	if (pulse_trig_leading_edge(pulse, &trigger, 0.05) == 1) {
		printf("Trigger found for pulse\n");
	}
	
	// Draw trigger data onto pulse_plot
	//point_list_plot_draw_hline(pulse_plot, pulse_trig_get_threshold(trigger));
	//point_list_plot_draw_vline(pulse_plot, point_get_x(point_list_get_point(pulse_trig_get_edge(trigger))));
	
	// Find peak for trigger
	/*
	point_list_p *peak = pulse_trig_find_peak_simple(trigger);
	point_t *peakpt = point_list_get_point(peak);
	point_list_plot_draw_crosshair(pulse_plot, point_get_x(peakpt), point_get_y(peakpt), 0.05);
	*/
	//pulse_peak_t *peak = pulse_trig_find_peak_simple(trigger);
	//point_list_plot_draw_pulse_peak(pulse_plot, peak, 0.025);
	
	pulse_peak_list_t *peaks = pulse_find_peaks_hplctrad(pulse, 500.0, 5.0, 2, 3);
	if (peaks && pulse_peak_list_size(peaks) != 0) {
		pulse_peak_list_p *position = pulse_peak_list_first(peaks);
		do {
			pulse_peak_t *peak = pulse_peak_list_get_peak(position);
			
			/*
			// Draw crosshair for takeoff
			point_list_p *takeoff = pulse_peak_get_takeoff(peak);
			point_list_plot_draw_crosshair(pulse_plot, point_list_get_point_x(takeoff), point_list_get_point_y(takeoff), 0.025);
			
			// Draw crosshair for apex
			point_list_p *apex = pulse_peak_get_apex(peak);
			point_list_plot_draw_crosshair(pulse_plot, point_list_get_point_x(apex), point_list_get_point_y(apex), 0.025);
			
			// Draw crosshair for touchdown
			point_list_p *touchdown = pulse_peak_get_touchdown(peak);
			point_list_plot_draw_crosshair(pulse_plot, point_list_get_point_x(touchdown), point_list_get_point_y(touchdown), 0.025);
			*/
			
			// Draw peak
			
			point_list_plot_draw_pulse_peak(pulse_plot, peak, 0.025);
			
		} while ((position = pulse_peak_list_next(position)));
	}
	
	/*
	if (1) {
		// Plot the data for pulse
		point_list_plot_init();
		point_list_plot_setenv(pulse);
		point_list_plot_all(pulse);
		point_list_plot_end();
	}
	*/
	
	
	
	// Cleanup
	//csv_file_decref(output);
	point_list_decref(pulse);
	pulse_trig_decref(trigger);
	point_list_plot_decref(pulse_plot);
	pulse_peak_list_decref(peaks);

}
