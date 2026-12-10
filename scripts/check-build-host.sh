#!/usr/bin/env bash
set -euo pipefail

# Chromium's Linux guide: 8 GiB RAM minimum, >16 GiB recommended,
# and at least 100 GiB free disk space.
required_disk_gb=100
required_ram_gb=8
recommended_ram_gb=16

if [[ ! -r /proc/meminfo ]]; then
  echo "Cannot read /proc/meminfo; run this check on Linux."
  exit 1
fi

total_ram_kb="$(awk '/MemTotal:/ { print $2; exit }' /proc/meminfo)"
total_ram_gb=$((total_ram_kb / 1024 / 1024))
available_disk_gb="$(df -BG --output=avail "$HOME" | tail -n 1 | tr -dc '0-9')"

echo "RYO / Chromium build host check"
echo "RAM:         $total_ram_gb GiB detected"
echo "Free disk:   $available_disk_gb GiB available on the HOME filesystem"
echo "CPU threads: $(nproc 2>/dev/null || echo unknown)"
echo

warnings=0

if (( total_ram_gb < required_ram_gb )); then
  echo "BLOCKER: less than $required_ram_gb GiB RAM; Chromium's documented Linux minimum is not met."
  warnings=$((warnings + 1))
elif (( total_ram_gb < recommended_ram_gb )); then
  echo "WARNING: Chromium recommends more than $recommended_ram_gb GiB RAM. Expect slow builds or memory pressure."
  warnings=$((warnings + 1))
fi

if [[ -z "$available_disk_gb" ]] || (( available_disk_gb < required_disk_gb )); then
  echo "WARNING: Chromium's Linux guide asks for at least $required_disk_gb GiB free disk space."
  warnings=$((warnings + 1))
fi

if (( warnings == 0 )); then
  echo "No resource warnings from this basic check. This does not guarantee a successful build."
else
  echo
  echo "$warnings resource warning(s). Build the small Rust crate first; use more RAM/storage for a full Chromium build."
fi

echo
echo "Rust core test:"
echo "  cargo test -p ryo-adblock"
echo
echo "This script only checks basic host resources; it does not install packages or change system settings."
