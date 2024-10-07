#!/bin/sh
docker run --rm -v $(pwd):/src -w /src multiarch/crossbuild /bin/bash -c "make"
