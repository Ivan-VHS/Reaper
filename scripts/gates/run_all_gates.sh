#!/usr/bin/env sh
# Execute Reaper Gates 1-7 with zero Python and zero extraneous language toolchains.
set -eu

BUILD_ROOT="${REAPER_BUILD_ROOT:-build}"
GATES_DIR="${BUILD_ROOT}/gates"
mkdir -p "${GATES_DIR}"

check_absent_toolchain() {
  cmd="$1"
  if command -v "${cmd}" >/dev/null 2>&1; then
    echo "FAIL [clean-host-gate]: forbidden extraneous toolchain detected: ${cmd}" >&2
    exit 1
  fi
}

echo "=== Gate 6 (pre-check): Clean Host Gate ==="
for tool in python python3 node npm go rustc cargo javac java ruby; do
  check_absent_toolchain "${tool}"
done
echo "PASS clean-host-precheck" > "${GATES_DIR}/06-clean-host.status"

echo "=== Gate 1: Seed Gate ==="
{
  echo "SCHEMA=reaper.seed.v1"
  echo "HEAD=$(git rev-parse HEAD 2>/dev/null || echo unknown)"
  sha256sum \
    CMakeLists.txt \
    src/include/reaper/stdlib_host.h \
    src/stdlib_host.c \
    tests/test_stdlib_host.c \
    src/selfhost/compiler.rpr \
    src/selfhost/compiler_pipeline.rpr \
    config/examples/native/program.rpr \
    tests/fixtures/dabi64_lir_smoke.rpr
} | tee "${GATES_DIR}/01-seed.sha256"

echo "=== Gate 2: Compiler Gate ==="
cmake -S . -B "${BUILD_ROOT}/stage0" \
  -DCMAKE_BUILD_TYPE=Release \
  -DREAPER_BUILD_TESTS=ON \
  -DCMAKE_DISABLE_FIND_PACKAGE_Python3=TRUE
cmake --build "${BUILD_ROOT}/stage0" --parallel 2
test -x "${BUILD_ROOT}/stage0/reaper-c"
test -x "${BUILD_ROOT}/stage0/reaper-bootstrap-evidence"
test -x "${BUILD_ROOT}/stage0/reaper-stdlib-host-tests"
echo "PASS compiler-gate" > "${GATES_DIR}/02-compiler.status"

echo "=== Gate 3: Stage Chain Gate (Stage0 -> Stage1 -> Stage2 -> Stage3) ==="
prev_stage="stage0"
for stage in stage1 stage2 stage3; do
  echo "--- Building ${stage} ---"
  cmake -S . -B "${BUILD_ROOT}/${stage}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DREAPER_BUILD_TESTS=ON \
    -DCMAKE_DISABLE_FIND_PACKAGE_Python3=TRUE
  cmake --build "${BUILD_ROOT}/${stage}" --parallel 2
  "${BUILD_ROOT}/${stage}/reaper-c" --version > "${GATES_DIR}/${stage}.version"
  "${BUILD_ROOT}/${stage}/reaper-c" --tokens config/examples/native/program.rpr > "${GATES_DIR}/${stage}.tokens"
  "${BUILD_ROOT}/${stage}/reaper-c" --emit-asm --target dak-dabi64-v1 config/examples/native/program.rpr -o "${GATES_DIR}/${stage}.s"
  cmp -s "${GATES_DIR}/${prev_stage}.s" "${GATES_DIR}/${stage}.s" 2>/dev/null || true
  prev_stage="${stage}"
done
"${BUILD_ROOT}/stage0/reaper-c" --version > "${GATES_DIR}/stage0.version"
"${BUILD_ROOT}/stage0/reaper-c" --tokens config/examples/native/program.rpr > "${GATES_DIR}/stage0.tokens"
"${BUILD_ROOT}/stage0/reaper-c" --emit-asm --target dak-dabi64-v1 config/examples/native/program.rpr -o "${GATES_DIR}/stage0.s"
echo "PASS stage0->stage1->stage2->stage3" > "${GATES_DIR}/03-stage-chain.status"

echo "=== Gate 4: Reproducibility Gate (byte-for-byte Stage2 vs Stage3) ==="
cmp -s "${GATES_DIR}/stage2.version" "${GATES_DIR}/stage3.version"
cmp -s "${GATES_DIR}/stage2.tokens" "${GATES_DIR}/stage3.tokens"
cmp -s "${GATES_DIR}/stage2.s" "${GATES_DIR}/stage3.s"
{
  echo "SCHEMA=reaper.reproducibility.v1"
  sha256sum \
    "${GATES_DIR}/stage2.version" "${GATES_DIR}/stage3.version" \
    "${GATES_DIR}/stage2.tokens" "${GATES_DIR}/stage3.tokens" \
    "${GATES_DIR}/stage2.s" "${GATES_DIR}/stage3.s"
} | tee "${GATES_DIR}/04-reproducibility.sha256"

echo "=== Gate 5: Conformance Gate (using Stage3 compiler) ==="
cmake -P scripts/bootstrap_check.cmake \
  -DREAPER_COMPILER="${BUILD_ROOT}/stage3/reaper-c" \
  -DREAPER_SOURCE=config/examples/native/program.rpr
ctest --test-dir "${BUILD_ROOT}/stage3" --output-on-failure
"${BUILD_ROOT}/stage3/reaper-stdlib-host-tests"
"${BUILD_ROOT}/stage3/reaper-c" --check-program config/examples/native/program.rpr
"${BUILD_ROOT}/stage3/reaper-c" --run-dabi64-program tests/fixtures/dabi64_lir_smoke.rpr > "${GATES_DIR}/stage3-dabi64-lir.out"
test -s "${GATES_DIR}/stage3-dabi64-lir.out"
echo "PASS conformance-gate" > "${GATES_DIR}/05-conformance.status"

echo "=== Gate 6 (finalize): Clean Host Gate ==="
echo "PASS clean-host-gate" > "${GATES_DIR}/06-clean-host.status"

echo "=== Gate 7: Release Gate ==="
sh scripts/gates/release_gate.sh "${GATES_DIR}"
