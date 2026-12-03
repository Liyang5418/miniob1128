#!/usr/bin/env bash

set -euo pipefail

readonly TOPDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
readonly BUILD_DIR="${MINIOB_BUILD_DIR:-${TOPDIR}/build}"
readonly DATA_DIR="$(mktemp -d /tmp/miniob-smoke.XXXXXX)"

pid=""
cleanup()
{
  if [[ -n "${pid}" ]]; then
    kill "${pid}" 2>/dev/null || true
    wait "${pid}" 2>/dev/null || true
  fi
  if [[ "${MINIOB_SMOKE_KEEP:-0}" != "1" ]]; then
    rm -rf "${DATA_DIR}"
  else
    echo "Smoke data kept at ${DATA_DIR}" >&2
  fi
}
trap cleanup EXIT

cd "${DATA_DIR}"
"${BUILD_DIR}/bin/observer" -f "${TOPDIR}/etc/observer.ini" -s "${DATA_DIR}/miniob.sock" \
  >"${DATA_DIR}/observer.out" 2>&1 &
pid=$!

for _ in $(seq 1 40); do
  if [[ -S "${DATA_DIR}/miniob.sock" ]]; then
    break
  fi
  sleep 0.25
done

if [[ ! -S "${DATA_DIR}/miniob.sock" ]]; then
  cat "${DATA_DIR}/observer.out"
  exit 1
fi

"${BUILD_DIR}/bin/obclient" -s "${DATA_DIR}/miniob.sock" <"${TOPDIR}/tools/manual_smoke.sql"
