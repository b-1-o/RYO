#!/usr/bin/env bash
set -euo pipefail

# Chromium's Linux guide: at least 8 GiB RAM (more than 16 GiB highly
# recommended) and at least 100 GB free disk space.
required_ram_bytes=$((8 * 1024 * 1024 * 1024))
recommended_ram_bytes=$((16 * 1024 * 1024 * 1024))
required_disk_bytes=$((100 * 1000 * 1000 * 1000))

if [[ ! -r /proc/meminfo ]]; then
  echo "Cannot read /proc/meminfo; run this check on Linux."
  exit 1
fi

total_ram_kib="$(awk '/MemTotal:/ { print $2; exit }' /proc/meminfo)"
total_ram_bytes=$((total_ram_kib * 1024))
available_disk_bytes="$(df -B1 --output=avail "$HOME" | awk 'NR == 2 { print $1 }')"
cpu_threads="$(nproc 2>/dev/null || echo unknown)"

ram_gib="$(awk -v bytes="$total_ram_bytes" 'BEGIN { printf "%.2f", bytes / (1024 * 1024 * 1024) }')"
disk_gb="$(awk -v bytes="$available_disk_bytes" 'BEGIN { printf "%.1f", bytes / 1000000000 }')"
disk_gib="$(awk -v bytes="$available_disk_bytes" 'BEGIN { printf "%.1f", bytes / (1024 * 1024 * 1024) }')"

echo "RYO / Chromium build host check"
echo "RAM:         \${ram_gib} GiB detected"
echo "Free disk:   \${disk_gb} GB (\${disk_gib} GiB) available on the HOME filesystem"
echo "CPU threads: $cpu_threads"
echo

warnings=0

if (( total_ram_bytes < required_ram_bytes )); then
  echo "BLOCKER: less than 8 GiB RAM; Chromium's documented Linux minimum is not met."
  warnings=$((warnings + 1))
elif (( total_ram_bytes < recommended_ram_bytes )); then
  echo "WARNING: Chromium highly recommends more than 16 GiB RAM. Expect slow builds or memory pressure."
  warnings=$((warnings + 1))
fi

if (( available_disk_bytes < required_disk_bytes )); then
  echo "WARNING: Chromium's Linux guide asks for at least 100 GB free disk space."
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
