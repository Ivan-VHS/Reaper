#!/usr/bin/env sh
# Gate 7 (Release Gate): fail closed unless Gates 1-6 all produced PASS evidence.
set -eu

GATES_DIR="${1:-build/gates}"

require_file() {
  f="${GATES_DIR}/$1"
  if [ ! -s "${f}" ]; then
    echo "RELEASE BLOCKED: missing or empty gate evidence: ${f}" >&2
    exit 1
  fi
}

require_pass() {
  f="${GATES_DIR}/$1"
  require_file "$1"
  if ! grep -q "^PASS " "${f}"; then
    echo "RELEASE BLOCKED: gate did not pass: ${f}" >&2
    exit 1
  fi
}

require_file "01-seed.sha256"
require_pass "02-compiler.status"
require_pass "03-stage-chain.status"
require_file "04-reproducibility.sha256"
require_pass "05-conformance.status"
require_pass "06-clean-host.status"

{
  echo "SCHEMA=reaper.release-gate.v1"
  echo "STATUS=PASS"
  echo "HEAD=$(git rev-parse HEAD 2>/dev/null || echo unknown)"
  sha256sum \
    "${GATES_DIR}/01-seed.sha256" \
    "${GATES_DIR}/02-compiler.status" \
    "${GATES_DIR}/03-stage-chain.status" \
    "${GATES_DIR}/04-reproducibility.sha256" \
    "${GATES_DIR}/05-conformance.status" \
    "${GATES_DIR}/06-clean-host.status"
} | tee "${GATES_DIR}/07-release-manifest.sha256"

echo "GATE 7 PASS: all release prerequisites verified."
