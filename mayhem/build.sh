#!/usr/bin/env bash
#
# mayhem/build.sh — build libbitcoin-system's fuzz harnesses and its unit test suite.
#
# Runs inside the commit image as `mayhem` in /mayhem. The base image exports CC/CXX,
# SANITIZER_FLAGS (ASan+UBSan, halting), LIB_FUZZING_ENGINE, STANDALONE_FUZZ_MAIN and SRC.
# Re-runnable (cmake/ninja incremental) and offline: upstream has no external dependencies
# (secp256k1 is in-tree), so nothing is fetched.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# libbitcoin reads multi-byte words through deliberately unaligned references
# (data/byte_cast.ipp, data/array_cast.ipp), which UBSan's alignment check reports on
# nearly every input. Only that one check is relaxed; ASan and the rest of UBSan halt.
UB_RELAX="-fno-sanitize=alignment"
[ -n "$SANITIZER_FLAGS" ] || UB_RELAX=""

# Common cmake options: static library, no console/cuda, SIMD off (upstream defaults).
# CMAKE_BUILD_TYPE=Release with the per-config flags overridden so only our flags apply
# (the stock Debug/Release flags would add plain -g = DWARF 5, or -O3 -DNDEBUG).
COMMON=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF
        -Dwith-console=OFF -Dwith-cuda=OFF)

# 1) Sanitized, coverage-instrumented library (build/ is gitignored upstream).
FUZZ_FLAGS="$SANITIZER_FLAGS $UB_RELAX $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"
cmake -S builds/cmake -B build/fuzz "${COMMON[@]}" -Dwith-tests=OFF \
    -DCMAKE_C_FLAGS="$FUZZ_FLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_FLAGS" \
    -DCMAKE_C_FLAGS_RELEASE="" -DCMAKE_CXX_FLAGS_RELEASE=""
cmake --build build/fuzz -j"$MAYHEM_JOBS" --target libbitcoin-system

# 2) Harnesses: libFuzzer binary + standalone reproducer each.
HFLAGS=(-std=c++20 -O1 $SANITIZER_FLAGS $UB_RELAX $DEBUG_FLAGS
        -I"$SRC/include" -I"$SRC/build/fuzz/include")
LIB="$SRC/build/fuzz/libbitcoin-system.a"
mkdir -p build/harness
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o build/harness/standalone_main.o
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o build/harness/lsan_off.o
pids=()
for src in mayhem/harnesses/fuzz_*.cpp; do
    name=$(basename "$src" .cpp)
    (
        # fuzzer-no-link: SanCov on the harness TU too (header-only stream readers live here).
        $CXX "${HFLAGS[@]}" -fsanitize=fuzzer-no-link -c "$src" -o "build/harness/$name.o"
        $CXX "${HFLAGS[@]}" $LIB_FUZZING_ENGINE "build/harness/$name.o" build/harness/lsan_off.o \
            "$LIB" -lpthread -o "$SRC/$name"
        $CXX "${HFLAGS[@]}" "build/harness/$name.o" build/harness/standalone_main.o \
            build/harness/lsan_off.o "$LIB" -lpthread -o "$SRC/$name-standalone"
    ) &
    pids+=($!)
    if [ "${#pids[@]}" -ge "$MAYHEM_JOBS" ]; then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
done
for p in "${pids[@]}"; do wait "$p"; done

# 3) Upstream unit test suite with the project's normal flags (no sanitizers), for test.sh.
cmake -S builds/cmake -B build/tests "${COMMON[@]}" -Dwith-tests=ON \
    -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build build/tests -j"$MAYHEM_JOBS" --target libbitcoin-system-test
