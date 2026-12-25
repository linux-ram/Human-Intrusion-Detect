#!/bin/sh
# Checks the command-line driver on the recorded traces in the repository.
set -u
DETECT="${1:-./detect}"
fail=0

ok()   { echo "ok: $1"; }
bad()  { echo "FAIL: $1"; fail=1; }

has()  { # has OUTPUT TEXT DESCRIPTION
  echo "$1" | grep -qF -- "$2" && ok "$3" || bad "$3"
}

out="$("$DETECT" C2v0800057.dat)" || bad "detect C2v0800057.dat exited with an error"
has "$out" "every 2000-th input sample, 12.5 Hz" "C2v0800057.dat is lowered from 25000 Hz to 12.5 Hz"
has "$out" "quiet lead-in added: 150 samples, 12 s" "default run adds a 12 s quiet lead-in"
has "$out" "windows classified: 7" "C2v0800057.dat gives 7 classified windows"
has "$out" "intruder decisions: 1" "C2v0800057.dat gives 1 intruder decision"
has "$out" "   176   88.1821  0.6798  1114  intruder" "C2v0800057.dat reports the intruder in the window ending at 88.1821 s"
has "$out" "lead-in windows not counted: 2" "C2v0800057.dat leaves the 2 lead-in windows out of the counts"

out="$("$DETECT" C2v0800016.dat)" || bad "detect C2v0800016.dat exited with an error"
has "$out" "every 800-th input sample, 12.5 Hz" "C2v0800016.dat is lowered from 10000 Hz to 12.5 Hz"
has "$out" "windows classified: 15" "C2v0800016.dat gives 15 classified windows"
has "$out" "intruder decisions: 1" "C2v0800016.dat gives 1 intruder decision"
has "$out" "   208   38.0399  2.0612  3377  intruder" "C2v0800016.dat reports the intruder in the window ending at 38.0399 s"

# Without the lead-in, the suppression flag never clears on these recordings.
out="$("$DETECT" --quiet 0 C2v0800057.dat)" || bad "--quiet 0 C2v0800057.dat exited with an error"
has "$out" "quiet lead-in: none" "--quiet 0 adds no lead-in"
has "$out" "windows classified: 0" "--quiet 0 leaves C2v0800057.dat with no complete window"
out="$("$DETECT" --quiet 0 C2v0800016.dat)" || bad "--quiet 0 C2v0800016.dat exited with an error"
has "$out" "windows classified: 7" "--quiet 0 gives 7 classified windows on C2v0800016.dat"
has "$out" "intruder decisions: 0" "--quiet 0 gives no intruder decision on C2v0800016.dat"

# Lead-in windows are labelled, and lead-in length is rounded to whole samples.
out="$("$DETECT" --quiet 20 C2v0800016.dat)"
has "$out" "quiet lead-in added: 250 samples, 20 s" "--quiet 20 adds 250 lead-in samples"
has "$out" "lead-in windows not counted: 8" "--quiet 20 leaves 8 lead-in windows out of the counts"
has "$out" "intruder decisions: 1" "--quiet 20 still gives 1 intruder decision on C2v0800016.dat"
echo "$out" | grep -q "lead-in, intruder" && bad "a lead-in window was reported as intruder" || ok "no lead-in window is reported as intruder"
out="$("$DETECT" --quiet 12.04 C2v0800016.dat)"
has "$out" "quiet lead-in added: 151 samples, 12.08 s" "--quiet 12.04 is rounded to 151 samples"

# Starting offset for the decimation.
out="$("$DETECT" --offset 799 C2v0800016.dat)"
has "$out" "every 800-th input sample from sample 800," "--offset 799 starts at input sample 800"
has "$out" "intruder decisions: 1" "--offset 799 still gives 1 intruder decision on C2v0800016.dat"

# Same input on another channel gives the same decisions, since channels are independent.
a="$("$DETECT" --channel 0 C2v0800057.dat | awk '$1 ~ /^[0-9]+$/ {print $NF}')"
b="$("$DETECT" --channel 2 C2v0800057.dat | awk '$1 ~ /^[0-9]+$/ {print $NF}')"
[ "$a" = "$b" ] && ok "channel 2 gives the same decisions as channel 0 for the same input" || bad "channel 2 differs from channel 0"

# Output stays narrow enough for a phone screen.
wide="$("$DETECT" C2v0800016.dat; "$DETECT" --offset 3 C2v0800057.dat; "$DETECT" --help 2>&1)"
[ "$(echo "$wide" | awk '{ if (length($0) > m) m = length($0) } END { print m + 0 }')" -le 48 ] && ok "output lines are at most 48 characters" || bad "an output line is longer than 48 characters"

"$DETECT" --channel 3 C2v0800057.dat >/dev/null 2>&1 && bad "channel 3 was accepted" || ok "channel 3 is rejected"
"$DETECT" missing-file.dat >/dev/null 2>&1 && bad "missing file was accepted" || ok "missing file is rejected"
"$DETECT" --quiet -1 C2v0800057.dat >/dev/null 2>&1 && bad "negative --quiet was accepted" || ok "negative --quiet is rejected"
"$DETECT" --quiet abc C2v0800057.dat >/dev/null 2>&1 && bad "non-numeric --quiet was accepted" || ok "non-numeric --quiet is rejected"
"$DETECT" --offset 999999 C2v0800057.dat >/dev/null 2>&1 && bad "--offset past the end was accepted" || ok "--offset past the end is rejected"

exit $fail
