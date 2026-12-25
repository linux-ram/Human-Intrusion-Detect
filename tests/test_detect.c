/* Checks the detector itself, by linking IntrusionDetectionAlgorithm.c.
 * Run from the repository root through `make test`.
 */
#include <stdio.h>
#include <stdlib.h>

int Analog_Classify(int data, int channel);

static int failures = 0;

static void check(int ok, const char *what)
{
    printf("%s: %s\n", ok ? "ok" : "FAIL", what);
    if (!ok) {
        failures++;
    }
}

/* Feeds n copies of one ADC value on a channel and counts returned codes. */
static void feed_constant(int adc, int channel, int n, int *intruder, int *none, int *pending)
{
    *intruder = *none = *pending = 0;
    for (int i = 0; i < n; i++) {
        int r = Analog_Classify(adc, channel);
        if (r == 1) {
            (*intruder)++;
        } else if (r == 0) {
            (*none)++;
        } else if (r == 2) {
            (*pending)++;
        } else {
            (*pending) += 1000; /* unexpected code */
        }
    }
}

int main(void)
{
    int intruder, none, pending;

    /* A constant input (DC level 2450) has no variation, so no intrusion. */
    feed_constant(2450, 0, 128 + 16 * 20, &intruder, &none, &pending);
    check(intruder == 0, "constant input gives no intruder decision");
    check(none == 21, "first decision after 128 samples, then every 16 samples");
    check(pending == 128 + 16 * 20 - 21, "other samples return 2 (no decision yet)");

    /* Channels keep separate state: channel 1 starts fresh. */
    feed_constant(2450, 1, 127, &intruder, &none, &pending);
    check(none == 0 && pending == 127, "channel 1 has its own buffer");
    feed_constant(2450, 1, 1, &intruder, &none, &pending);
    check(none == 1, "channel 1 decides on its 128th sample");

    return failures ? 1 : 0;
}
