#!/bin/bash
# Opens an x86-64 Linux shell (gcc, make, gdb) with this folder mounted at /work.
# Usage: ./dev.sh            -> interactive shell
#        ./dev.sh make run   -> run a single command
cd "$(dirname "$0")"
open -a Docker >/dev/null 2>&1
until docker info >/dev/null 2>&1; do sleep 1; done
docker image inspect b7env >/dev/null 2>&1 || docker build --platform linux/amd64 -t b7env .
docker run --rm -it --platform linux/amd64 -v "$PWD":/work -w /work b7env "${@:-bash}"
