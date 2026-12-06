#!/usr/bin/env bash
# tools/test-merge.sh: the merge test set (docs/UNIVERSE_DECISIONS.md, "The merge test set: the PC and the handheld").
# Only the two builds the game ships as are tested (owner decision, 2026-12-04):
#
#   PC        x86-64 Linux: a plain and a sanitized build (H11); run.sh, run_debug_menu.sh and
#             every region replay on both, no sanitizer reports; expansion's test suite
#             (make check); the platform tests; every region map names only its own flags,
#             vars and trainers (tools/universe/check_region_names.py); every rock and tree has
#             its own flag (tools/universe/obstacle_flags.py --check).
#   handheld  AArch64, run under qemu-aarch64 (H9): the build and its package; run.sh,
#             run_debug_menu.sh and every region replay, with the same frame counts as the PC;
#             a save carried PC -> handheld -> PC.
#
# Usage, from anywhere:  tools/test-merge.sh [OUTDIR]     (default: a new directory under /tmp)
# Prints a line per check and a summary; exit 0 when every check passes. Takes about 15 minutes; longer after a clean build.
set -u
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root" || exit 2
out="${1:-$(mktemp -d /tmp/test-merge.XXXXXX)}"
mkdir -p "$out" || exit 2
jobs="$(nproc)"
failures=0

# check NAME STATUS [DETAIL]: one result line; a nonzero STATUS is a failure.
check() {
    if [ "$2" -eq 0 ]; then echo "pass  $1 ${3:-}"; else echo "FAIL  $1 (status $2) ${3:-}"; failures=$((failures + 1)); fi
}

# The region replays: every tests/smoke/*.replay but the ones run.sh, run_debug_menu.sh and the
# save scripts play themselves.
replays=()
for r in tests/smoke/*.replay; do
    case "$(basename "$r" .replay)" in opening | opening_start | debug_menu | cross_*) ;; *) replays+=("$(basename "$r" .replay)") ;; esac
done

# run_replays KIND BINARY: every region replay, $jobs at a time; writes KIND_NAME/log.txt.
run_replays() {
    local kind="$1" binary="$2"
    printf '%s\n' "${replays[@]}" | xargs -P "$jobs" -I{} sh -c '
        o="$1/$2_{}"; mkdir -p "$o"
        timeout 3600 "$3" --headless --silent --unthrottled --replay tests/smoke/{}.replay --out "$o" \
            --save "$o/s.sav" --rtc-offset "$o/s.rtc" --rtc-fixed 1700000000 > "$o/log.txt" 2>&1
        echo $? > "$o/status"' _ "$out" "$kind" "$binary"
    for r in "${replays[@]}"; do
        check "$kind $r" "$(cat "$out/${kind}_$r/status")" "$(tail -1 "$out/${kind}_$r/log.txt" | cut -c1-80)"
    done
}

# smoke KIND BINARY: run.sh and run_debug_menu.sh.
smoke() {
    tests/smoke/run.sh "$2" "$out/$1_run" > "$out/$1_run.log" 2>&1
    check "$1 run.sh" $? "$(tail -1 "$out/$1_run.log" | cut -c1-80)"
    tests/smoke/run_debug_menu.sh "$2" "$out/$1_dbg" > "$out/$1_dbg.log" 2>&1
    check "$1 run_debug_menu.sh" $? "$(tail -1 "$out/$1_dbg.log" | cut -c1-80)"
}

echo "== PC (x86-64 Linux); logs in $out"
python3 -I tools/universe/check_region_names.py > "$out/region_names.log" 2>&1
check "region names" $? "$(tail -1 "$out/region_names.log" | cut -c1-80)"
python3 -I tools/universe/gen_learnset_data.py --check > "$out/learnset_data.log" 2>&1
check "learnset data" $? "$(tail -1 "$out/learnset_data.log" | cut -c1-80)"
python3 -I tools/universe/obstacle_flags.py --check > "$out/obstacle_flags.log" 2>&1
check "rock and tree flags" $? "$(tail -1 "$out/obstacle_flags.log" | cut -c1-80)"
python3 -I tools/universe/story_jumps.py --check > "$out/story_jumps.log" 2>&1
check "story jumps" $? "$(tail -1 "$out/story_jumps.log" | cut -c1-80)"
tools/build-native.sh --os linux > "$out/pc_build.log" 2>&1
check "pc build" $?
make -f Makefile.native -j"$jobs" native BITS=64 SANITIZE=1 > "$out/san_build.log" 2>&1
check "pc sanitized build" $?
export ASAN_OPTIONS=halt_on_error=0
smoke pc build/native64/pokeemerald-native
run_replays pc build/native64/pokeemerald-native
smoke san build/native64-san/pokeemerald-native
run_replays san build/native64-san/pokeemerald-native
reports="$(grep -l "ERROR: AddressSanitizer\|runtime error:" "$out"/san_*/log.txt "$out"/san_*.log 2>/dev/null)"
check "no sanitizer reports" "$([ -z "$reports" ] && echo 0 || echo 1)" "$reports"
make -f Makefile.native -j"$jobs" check BITS=64 > "$out/check.log" 2>&1
check "make check" $? "$(grep -E "PASSED" "$out/check.log" | tail -1 | sed 's/\x1b\[[0-9;]*m//g' | tr -s ' ')"
make -C platform test BITS=64 > "$out/platform.log" 2>&1
check "platform tests" $?

echo "== handheld (AArch64 under qemu)"
export QEMU_LD_PREFIX=/usr/aarch64-linux-gnu
# native as well: the package leaves out libSDL2 (the device has its own), qemu needs it beside
# the executable.
make -f Makefile.native -j"$jobs" native handheld-package BITS=64 NATIVE_ARCH=aarch64 > "$out/arm_build.log" 2>&1
check "handheld build and package" $?
arm=build/native64-aarch64/pokeemerald-native
smoke arm "$arm"
run_replays arm "$arm"
for r in "${replays[@]}"; do
    pc_frames="$(tail -1 "$out/pc_$r/log.txt")" arm_frames="$(tail -1 "$out/arm_$r/log.txt")"
    check "same frame count, $r" "$([ "$pc_frames" = "$arm_frames" ] && echo 0 || echo 1)" "($pc_frames / $arm_frames)"
done
x="$out/carry"
tests/smoke/run_cross_os.sh save build/native64/pokeemerald-native "$x/s" > "$out/carry_save.log" 2>&1
check "save on the PC" $?
tests/smoke/run_cross_os.sh load "$arm" "$x/s/work/from" "$x/l" > "$out/carry_load.log" 2>&1
check "continue it on the handheld, save again" $?
tests/smoke/run_cross_os.sh back build/native64/pokeemerald-native "$x/s/work/from" "$x/l/work/again" "$x/b" \
    > "$out/carry_back.log" 2>&1
check "continue that on the PC" $?

echo "== $failures failure(s); logs in $out"
[ "$failures" -eq 0 ]
