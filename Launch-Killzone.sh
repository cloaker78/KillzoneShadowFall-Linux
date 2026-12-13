#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"

if ! command -v python3 >/dev/null 2>&1; then
    echo "Python 3 is required to run the Killzone launcher." >&2
    exit 1
fi

if ! python3 -c "import tkinter" >/dev/null 2>&1; then
    echo "Python Tkinter is required (e.g. 'sudo pacman -S tk' on Arch/CachyOS or 'sudo apt install python3-tk' on Debian/Ubuntu)." >&2
    exit 1
fi

exec python3 launcher/kzsf_local.py "$@"
