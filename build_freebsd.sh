#!/bin/sh
docker build -t freebsd-cross -f Dockerfile.freebsd . || exit 1
docker run --rm -v $(pwd):/src -w /src freebsd-cross /bin/bash -c "make"
