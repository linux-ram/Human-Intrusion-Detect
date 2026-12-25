# Build and test the PIR intrusion detector.
#   make          build the command-line detector (./detect)
#   make test     build and run the tests
#   make run      run the detector on the two recorded traces
#   make clean    remove built files

CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2
LDLIBS  := -lm

DETECT_SRC := src/detect.c IntrusionDetectionAlgorithm.c

.PHONY: all test run clean

all: detect

detect: $(DETECT_SRC)
	$(CC) $(CFLAGS) -o $@ $(DETECT_SRC) $(LDLIBS)

tests/test_algorithm_constants: tests/test_algorithm_constants.c IntrusionDetectionAlgorithm.c
	$(CC) $(CFLAGS) -o $@ $<

tests/test_detect: tests/test_detect.c IntrusionDetectionAlgorithm.c
	$(CC) $(CFLAGS) -o $@ tests/test_detect.c IntrusionDetectionAlgorithm.c $(LDLIBS)

test: detect tests/test_algorithm_constants tests/test_detect
	./tests/test_algorithm_constants
	./tests/test_detect
	sh tests/test_cli.sh ./detect

run: detect
	./detect C2v0800057.dat
	./detect C2v0800016.dat

clean:
	rm -f detect tests/test_algorithm_constants tests/test_detect
