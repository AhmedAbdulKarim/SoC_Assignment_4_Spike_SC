FROM ubuntu:22.04

# Prevent interactive prompts
ENV DEBIAN_FRONTEND=noninteractive

# Step 1: Install tools (No sudo)
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    wget \
    tar \
    git \
    vim \
    clang \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /tmp

# Step 2 & 3: Download actual 3.0.2 tarball from Accellera's GitHub and extract
RUN wget https://github.com/accellera-official/systemc/archive/refs/tags/3.0.2.tar.gz -O systemc-3.0.2.tar.gz \
    && tar -xzvf systemc-3.0.2.tar.gz \
    && rm systemc-3.0.2.tar.gz

# Step 4 & 5: Build and Install with C++20
WORKDIR /tmp/systemc-3.0.2/build
RUN cmake .. -DCMAKE_CXX_STANDARD=20 -DCMAKE_INSTALL_PREFIX=/usr/local/systemc-3.0.2 \
    && make -j$(nproc) \
    && make install

# Set environment variables for the linker
ENV SYSTEMC_HOME=/usr/local/systemc-3.0.2
ENV LD_LIBRARY_PATH=$SYSTEMC_HOME/lib:$SYSTEMC_HOME/lib64:$LD_LIBRARY_PATH

# Clean up
WORKDIR /root
RUN rm -rf /tmp/systemc*

CMD ["/bin/bash"]

ENV DEBIAN_FRONTEND=noninteractive
ENV RISCV=/opt/riscv
ENV PATH=${RISCV}/bin:${PATH}
ENV LD_LIBRARY_PATH=${RISCV}/lib:${LD_LIBRARY_PATH}

# 1. Install dependencies for riscv-gnu-toolchain, Spike, and plotting
RUN apt-get update && apt-get install -y \
    autoconf automake autotools-dev curl python3 python3-pip \
    python3-matplotlib python3-numpy \
    libmpc-dev libmpfr-dev libgmp-dev gawk bison flex texinfo \
    gperf libtool patchutils bc zlib1g-dev libexpat-dev \
    ninja-build pkg-config libglib2.0-dev libslirp-dev \
    device-tree-compiler libboost-dev libboost-regex-dev libboost-system-dev \
    && rm -rf /var/lib/apt/lists/*

# 2. Build riscv-gnu-toolchain (Newlib / RV64GC) from source
WORKDIR /tmp
RUN git clone https://github.com/riscv-collab/riscv-gnu-toolchain.git \
    && cd riscv-gnu-toolchain \
    && ./configure --prefix=${RISCV} \
    && make -j4 \
    && cd /tmp && rm -rf /tmp/riscv-gnu-toolchain

# 3. Build riscv-pk (Proxy Kernel) from source
RUN git clone --depth 1 https://github.com/riscv-software-src/riscv-pk.git \
    && mkdir -p riscv-pk/build && cd riscv-pk/build \
    && ../configure --prefix=${RISCV} --host=riscv64-unknown-elf --with-arch=rv64imafdc_zicsr_zifencei \
    && make -j4 \
    && make install \
    && cd /tmp && rm -rf /tmp/riscv-pk

# 4. Clone, patch, and build Spike RISC-V ISS at exact commit
ENV SPIKE_HOME=/opt/spike
ENV PATH=${SPIKE_HOME}/bin:${PATH}
ENV LD_LIBRARY_PATH=${SPIKE_HOME}/lib:${LD_LIBRARY_PATH}

COPY spike_patch/spike_changes.patch /tmp/spike_changes.patch
RUN sed -i 's/\r$//' /tmp/spike_changes.patch \
    && git clone https://github.com/riscv-software-src/riscv-isa-sim.git /tmp/riscv-isa-sim \
    && cd /tmp/riscv-isa-sim \
    && git checkout 7df94dc089650d157b48cfb2f6bf935166fc6124 \
    && git submodule update --init --recursive \
    && git apply /tmp/spike_changes.patch \
    && mkdir -p build && cd build \
    && ../configure --prefix=${SPIKE_HOME} \
    && make -j$(nproc) \
    && make install \
    && rm -rf /tmp/riscv-isa-sim /tmp/spike_changes.patch

# 5. Build MESS ptr_chase benchmark and SystemC + Spike co-simulator
WORKDIR /app
COPY mess/ /app/mess/
COPY sim/ /app/sim/
COPY run_repro.sh /app/run_repro.sh

RUN sed -i 's/\r$//' /app/run_repro.sh \
    && chmod +x /app/run_repro.sh \
    && cd /app/mess \
    && g++ -O3 -DARRAY_ELEMS=4096 -DCACHE_LINE=64 arraygen.c -o arraygen \
    && ./arraygen \
    && awk '{for(i=0; i<200; i++) print}' loop_template.h > loop.h \
    && riscv64-unknown-elf-gcc -O0 -DARRAY_ELEMS=4096 -DITERS=100 -DCACHE_LINE=64 ptr_chase_spike.c -o ptr_chase_rv \
    && cd /app/sim \
    && make SPIKE_HOME=${SPIKE_HOME}

CMD ["/app/run_repro.sh"]
