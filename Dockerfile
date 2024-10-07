FROM multiarch/crossbuild

# Install any additional libraries if needed
RUN apt-get update && apt-get install -y \
    libssl-dev \
    && rm -rf /var/lib/apt/lists/*

# Set environment variables for cross-compilation
ENV CROSS_TRIPLE=x86_64-linux-gnu
ENV CC=${CROSS_TRIPLE}-gcc
ENV CXX=${CROSS_TRIPLE}-g++
ENV AR=${CROSS_TRIPLE}-ar
ENV LD=${CROSS_TRIPLE}-ld
