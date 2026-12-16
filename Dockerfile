# Student Information System - application image
#
# Stages
#   build-base : compiler and libraries (shared by the stages below)
#   build      : compiles the "sis" program (no tests)
#   test       : compiles the program AND the tests; used by scripts/test.sh
#   runtime    : small final image (this is what you run and push to Docker Hub)
#
# "docker build ." builds the LAST stage, which is runtime.

FROM ubuntu:24.04 AS build-base
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends g++ cmake make pkg-config libpqxx-dev \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src

FROM build-base AS build
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIS_BUILD_TESTS=OFF \
 && cmake --build build -j"$(nproc)"

FROM build-base AS test
RUN apt-get update \
 && apt-get install -y --no-install-recommends libgtest-dev \
 && rm -rf /var/lib/apt/lists/*
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
COPY tests ./tests
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DSIS_BUILD_TESTS=ON \
 && cmake --build build -j"$(nproc)"
# Needs TEST_DB_* variables; scripts/test.sh provides them.
CMD ["./build/sis_tests"]

FROM ubuntu:24.04 AS runtime
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends libpqxx-7.8t64 libpq5 \
 && rm -rf /var/lib/apt/lists/* \
 && useradd --system --create-home --uid 10001 sis \
 && mkdir -p /var/log/sis \
 && chown sis /var/log/sis

COPY --from=build /src/build/sis /usr/local/bin/sis

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="C++ Student Information System (CLI) for PostgreSQL" \
      org.opencontainers.image.version="1.0.0"

USER sis
ENV SIS_LOG_FILE=/var/log/sis/sis.log

# The container stays up and waits; commands are run with "docker exec"
# (the ./sis wrapper does this for you).
CMD ["sleep", "infinity"]
