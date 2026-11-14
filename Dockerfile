FROM --platform=linux/amd64 ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential gdb make qemu-user && rm -rf /var/lib/apt/lists/*
# Docker on Apple Silicon runs x86 via Rosetta, which has no ptrace -> plain gdb can't attach.
# qgdb: run the target under qemu's gdbstub and connect gdb to it.
RUN printf '%s\n' '#!/bin/bash' \
 'prog="$1"; shift; port=${QGDB_PORT:-1234}' \
 'qemu-x86_64 -g $port "$prog" "$@" &' \
 'sleep 0.5' \
 'gdb -q -ex "target remote :$port" "$prog"' \
 'wait' > /usr/local/bin/qgdb && chmod +x /usr/local/bin/qgdb
WORKDIR /work
CMD ["bash"]
