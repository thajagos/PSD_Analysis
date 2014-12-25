P=PSD_Analysis
OBJECTS= PSD_Analysis.o  main.o csv_file.o data_abstract.o data_real.o pulse.o plot.o
CFLAGS = -g -Wall -O0 -std=gnu11 `pkg-config --cflags jansson gsl plplotd`
LDLIBS=-L/opt/local/lib -ljansson `pkg-config --libs jansson gsl plplotd`
CC=gcc

$(P): $(OBJECTS)

test: $(OBJECTS)
