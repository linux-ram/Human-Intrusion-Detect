/* Command-line driver for IntrusionDetectionAlgorithm.c.
 *
 * Reads a recorded PIR trace (two columns: time in seconds, amplitude in
 * volts), converts it to the integer ADC samples the detector expects,
 * lowers the rate to the detector's sampling rate, and feeds every sample
 * to Analog_Classify(), the entry point of the original algorithm.
 *
 * Before the recording, the driver can feed a quiet lead-in: a stretch of
 * the resting level (ADC 2450, the DC level in the algorithm). The
 * detector starts with its suppression flag set, so it reports an intruder
 * only after its projection has been below 0 once. A recording that starts
 * during an event may never give it that chance. The lead-in is synthetic
 * input added by this driver; it is not part of the recording.
 *
 * The algorithm itself is not modified; this file only prepares its input
 * and prints its output.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int Analog_Classify(int data, int channel);

/* Detector sampling rate, from the M.Sc.(Engg.) thesis, Section 2.11,
 * page 21: "Sampling frequency (fs) was chosen to be 12.5Hz". The ISSNIP
 * 2009 paper gives the same value. Samples are 80 ms apart (thesis,
 * Section 2.14, page 24). */
#define DETECTOR_RATE_HZ 12.5
#define ADC_FULL_SCALE_V 2.5    /* assumed: 12-bit ADC, 2.5 V reference */
#define ADC_LEVELS 4096.0
#define RESTING_ADC 2450        /* DC level in the algorithm (AVERAGE_2) */
#define DEFAULT_QUIET_S 12.0    /* default quiet lead-in, in seconds */
#define MAX_CHANNELS 3

static void usage(const char *prog)
{
    fprintf(stderr,
            "usage: %s [options] FILE\n"
            "  FILE            trace, two columns:\n"
            "                  time (s), volts\n"
            "  --channel N     channel 0, 1 or 2\n"
            "                  (default 0)\n"
            "  --rate HZ       detector rate in Hz\n"
            "                  (default 12.5)\n"
            "  --every K       keep every K-th input\n"
            "                  sample\n"
            "  --offset J      skip the first J input\n"
            "                  samples (default 0)\n"
            "  --quiet SECONDS quiet lead-in of ADC 2450\n"
            "                  before the recording\n"
            "                  (default 12, 0 = none)\n",
            prog);
}

/* Converts volts to a 12-bit ADC value, clipped to 0..4095. */
static long to_adc(double volts)
{
    long adc = lround(volts * ADC_LEVELS / ADC_FULL_SCALE_V);
    if (adc < 0) {
        return 0;
    }
    if (adc > 4095) {
        return 4095;
    }
    return adc;
}

int main(int argc, char **argv)
{
    const char *path = NULL;
    int channel = 0;
    double rate = DETECTOR_RATE_HZ;
    double quiet_s = DEFAULT_QUIET_S;
    long every = 0;
    long offset = 0;
    FILE *f;
    double *t = NULL, *v = NULL;
    size_t n = 0, cap = 0, i;
    long kept = 0, windows = 0, intrusions = 0, clutter = 0;
    long lead = 0, lead_windows = 0, lead_intrusions = 0;
    double dt, period;

    for (int a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--channel") == 0 && a + 1 < argc) {
            channel = atoi(argv[++a]);
        } else if (strcmp(argv[a], "--rate") == 0 && a + 1 < argc) {
            rate = atof(argv[++a]);
        } else if (strcmp(argv[a], "--every") == 0 && a + 1 < argc) {
            every = atol(argv[++a]);
        } else if (strcmp(argv[a], "--offset") == 0 && a + 1 < argc) {
            offset = atol(argv[++a]);
        } else if (strcmp(argv[a], "--quiet") == 0 && a + 1 < argc) {
            char *end;
            quiet_s = strtod(argv[++a], &end);
            if (end == argv[a] || *end != '\0') {
                usage(argv[0]);
                return 2;
            }
        } else if (strcmp(argv[a], "--help") == 0 || strcmp(argv[a], "-h") == 0) {
            usage(argv[0]);
            return 0;
        } else if (argv[a][0] == '-' || path != NULL) {
            usage(argv[0]);
            return 2;
        } else {
            path = argv[a];
        }
    }
    if (path == NULL || channel < 0 || channel >= MAX_CHANNELS || rate <= 0.0 ||
        offset < 0 || !(quiet_s >= 0.0) || quiet_s > 1e6) {
        usage(argv[0]);
        return 2;
    }

    f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", path);
        return 1;
    }
    for (;;) {
        double ti, vi;
        int got = fscanf(f, "%lf %lf", &ti, &vi);
        if (got == EOF) {
            break;
        }
        if (got != 2) {
            fprintf(stderr, "%s: expected two numbers per line (time volts) near sample %zu\n", path, n + 1);
            fclose(f);
            free(t);
            free(v);
            return 1;
        }
        if (n == cap) {
            cap = cap ? cap * 2 : 4096;
            t = realloc(t, cap * sizeof *t);
            v = realloc(v, cap * sizeof *v);
            if (t == NULL || v == NULL) {
                fprintf(stderr, "out of memory\n");
                return 1;
            }
        }
        t[n] = ti;
        v[n] = vi;
        n++;
    }
    fclose(f);
    if (n < 2) {
        fprintf(stderr, "%s: fewer than two samples\n", path);
        return 1;
    }

    dt = (t[n - 1] - t[0]) / (double)(n - 1);
    if (dt <= 0.0) {
        fprintf(stderr, "%s: time column is not increasing\n", path);
        return 1;
    }
    if (every <= 0) {
        every = lround(1.0 / (rate * dt));
        if (every < 1) {
            every = 1;
        }
    }
    if ((size_t)offset >= n) {
        fprintf(stderr, "--offset %ld skips the whole recording\n", offset);
        free(t);
        free(v);
        return 2;
    }
    period = dt * (double)every;
    lead = lround(quiet_s / period);

    printf("file: %s\n", path);
    printf("input: %zu samples, %.6g Hz\n", n, 1.0 / dt);
    if (offset > 0) {
        printf("every %ld-th input sample from sample %ld,\n", every, offset + 1);
        printf("%.6g Hz, channel %d\n", 1.0 / period, channel);
    } else {
        printf("every %ld-th input sample, %.6g Hz, channel %d\n",
               every, 1.0 / period, channel);
    }
    printf("conversion: ADC = round(volts * 4096 / 2.5)\n");
    if (lead > 0) {
        printf("quiet lead-in added: %ld samples, %.4g s\n", lead, lead * period);
        printf("of resting level ADC %d (%.4f V)\n", RESTING_ADC,
               RESTING_ADC * ADC_FULL_SCALE_V / ADC_LEVELS);
    } else {
        printf("quiet lead-in: none\n");
    }
    printf("\n%6s %9s %7s %5s  %s\n", "sample", "time_s", "volts", "adc", "result");

    /* Quiet lead-in. Its samples are placed on the recording's time axis,
     * one detector period apart, ending one period before the first sample
     * kept from the recording. */
    for (long j = 0; j < lead; j++) {
        int result;
        kept++;
        result = Analog_Classify(RESTING_ADC, channel);
        if (result == 2) {
            continue; /* window not complete yet */
        }
        lead_windows++;
        if (result == 1) {
            lead_intrusions++;
        }
        printf("%6ld %9.4f %7.4f %5d  %s\n", kept,
               t[offset] - (double)(lead - j) * period,
               RESTING_ADC * ADC_FULL_SCALE_V / ADC_LEVELS, RESTING_ADC,
               result == 1 ? "lead-in, intruder" : "lead-in");
    }

    for (i = (size_t)offset; i < n; i += (size_t)every) {
        long adc = to_adc(v[i]);
        int result;
        kept++;
        result = Analog_Classify((int)adc, channel);
        if (result == 2) {
            continue; /* window not complete yet */
        }
        windows++;
        if (result == 1) {
            intrusions++;
        } else {
            clutter++;
        }
        printf("%6ld %9.4f %7.4f %5ld  %s\n", kept, t[i], v[i], adc,
               result == 1 ? "intruder" : "no intruder");
    }

    printf("\nwindows classified: %ld\n", windows);
    printf("intruder decisions: %ld\n", intrusions);
    printf("no-intruder decisions: %ld\n", clutter);
    if (lead_windows > 0) {
        printf("lead-in windows not counted: %ld\n", lead_windows);
    }
    if (lead_intrusions > 0) {
        printf("intruder decisions in lead-in: %ld\n", lead_intrusions);
    }
    free(t);
    free(v);
    return 0;
}
