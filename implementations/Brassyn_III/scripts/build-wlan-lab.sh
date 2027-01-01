#!/bin/bash
# Disposable dependency build only. No association, no credentials, no SD writes.
set -euo pipefail
: "${HB_JOB_DIR:?Use hb-dev-job Brassyn-III}"
src="${1:?P10 Circle build}"
[[ "$(git -C "$src" rev-parse HEAD)" = 20bc3101116de089a9a6deb6d5d909725cbf26be ]]
cd "$HB_JOB_DIR"
cp -R "$src" circle
cd circle
git submodule update --init addon/wlan/hostap
[[ "$(git -C addon/wlan/hostap rev-parse HEAD)" = 966cab4a3bc958e7ff304a46d91a6172a1bfecaf ]]
make -C lib/sched -j4
make -C lib/net -j4
make -C addon/wlan -j4
make -C addon/wlan/hostap/wpa_supplicant -f Makefile.circle -j4
printf 'WLAN_DEPENDENCY_BUILD_PASS %s\n' "$HB_JOB_DIR"
