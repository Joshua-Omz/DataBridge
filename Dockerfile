# Stage 1: Build C11 engine and run CTest unit suite
FROM debian:bookworm-slim AS c-builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    pkg-config \
    libjansson-dev \
    libxml2-dev \
    libcurl4-openssl-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY engine/CMakeLists.txt ./
COPY engine/include/ ./include/
COPY engine/src/ ./src/
COPY engine/tests/ ./tests/

RUN cmake -S . -B build \
 && cmake --build build \
 && ctest --test-dir build --output-on-failure

# Stage 2: Build Go API orchestration backend (uses cached debian:bookworm-slim base)
FROM debian:bookworm-slim AS go-builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    golang-go \
    ca-certificates \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /backend
COPY backend/go.mod ./
COPY backend/main.go ./
COPY backend/internal/ ./internal/
RUN CGO_ENABLED=0 GOOS=linux go build -trimpath -ldflags="-s -w" -o /out/databridge-backend .

# Stage 3: Minimal runtime image with C CLI, Go backend, and modular frontend
FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    libjansson4 \
    libxml2 \
    libcurl4 \
 && rm -rf /var/lib/apt/lists/* \
 && useradd --create-home --shell /bin/bash databridge

WORKDIR /app

COPY --from=c-builder /src/build/databridge /app/engine/build/databridge
COPY --from=go-builder /out/databridge-backend /app/databridge-backend
COPY frontend/ /app/frontend/
COPY examples/ /app/examples/
COPY demo.sh /app/demo.sh

RUN chmod +x /app/engine/build/databridge /app/databridge-backend /app/demo.sh \
 && chown -R databridge:databridge /app

USER databridge
EXPOSE 8080

CMD ["/app/databridge-backend", "-addr", ":8080", "-bin", "/app/engine/build/databridge", "-frontend", "/app/frontend"]
