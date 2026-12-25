# Human-Intrusion-Detect

A small, fast algorithm that detects a person moving past a passive infrared (PIR) motion sensor, even when moving vegetation triggers the sensor too. It is written in C for wireless sensor nodes and was field tested in a network of 15 to 20 nodes.

This is the code from my master's thesis and an ISSNIP 2009 paper. It also includes the closed-form model of the sensor signal from that work.

![Animated plots of four sprints, with the detector on top and a count of ones below. Both methods catch all four sprints, and repeat alarms are dropped for both.](intrusion.gif)

Figure 1: Both methods catch all four sprints.

![Animated plots of clutter from a fern, with the detector on top and a count of ones below. Every alarming window is marked. The detector alarms in 8 of 55 windows and the count in all 55.](clutter.gif)

Figure 2: On the fern, the count alarms in all 55 windows, so it is unusable there. The detector alarms in 8.

![Side-by-side plots of the four sprints and the fern, with the detector on top and a count of ones below. Both methods catch all four sprints. On the fern, the detector alarms in 8 of 55 windows and the count in all 55.](comparison.png)

Figure 3: Both recordings side by side, with the same settings. The ones and zeros use estimated comparator levels.

![Online phase of the intrusion detection algorithm](IntrusionDetectAlgoOnlinePhase.png)

Figure 4: Online phase of the intrusion detection algorithm.

## Run it

You need a C compiler and `make`.

```sh
make
./detect C2v0800016.dat
make test
```

Part of the output:

```text
sample    time_s   volts   adc  result
   160   34.2000  1.5069  2469  no intrusion
   176   35.4800  1.5412  2525  no intrusion
   192   36.7600  1.5762  2582  no intrusion
   208   38.0399  2.0612  3377  Intrusion!
   224   39.3199  1.6519  2707  no intrusion
...
intrusions: 1
```

The other recording, `C2v0800057.dat`, also gives one intrusion. Run `./detect --help` for the options.

## How it works

1. Take the last 128 samples from the sensor, about 10 seconds.
2. Run a Haar transform, which needs only additions and subtractions.
3. Add up the signal energy in 8 frequency bands.
4. Classify the result with a linear SVM trained offline.

It decides every 16 samples, about 1.3 seconds, and reports each event once.

## Notes on the recordings

- The detector runs at 12.5 samples per second, as in the thesis. The recordings were sampled faster, so `detect` keeps only the samples it needs.
- These recordings are short, so `detect` adds 12 seconds of artificial quiet signal before each one to let the detector settle. Without it (`--quiet 0`), neither recording gives an intrusion.
- Converting volts to sensor readings assumes a 12-bit converter with a 2.5 V reference.
- The recordings are not labeled, so this output is not a measure of accuracy. The paper has the field results.

## Files

- `IntrusionDetectionAlgorithm.c`: the detector
- `src/detect.c`: runs the detector on a recording
- `PIRSensorAnalyticalModel.m`: compares a model of the sensor signal with a recording
- `ZeroCrossingIndexDetector.m`: finds zero crossings in a recording

The two `.m` scripts are MATLAB code. The SVM training code is not included.

## References

- R. Subramanian, "A Low-Complexity Algorithm for Intrusion Detection in a PIR-Based Wireless Sensor Network," master's thesis, Indian Institute of Science. [PDF](https://ram-subramanian.vercel.app/files/MSc-Thesis.pdf), [IISc page](https://etd.iisc.ac.in/handle/2005/1384)
- Abu Sajana R., R. Subramanian, P. Vijay Kumar, S. Krishnan, B. Amrutur, J. Sebastian, M. Hegde, S. V. R. Anand, "A Low-Complexity Algorithm for Intrusion Detection in a PIR-Based Wireless Sensor Network," ISSNIP 2009. [PDF](https://ram-subramanian.vercel.app/files/ISSNIP-2009.pdf), [DOI](https://doi.org/10.1109/ISSNIP.2009.5416798)
- SmartDetect WSN Team, "SmartDetect: An efficient WSN implementation for intrusion detection," COMSNETS 2010.

## License

[MIT](LICENSE)
