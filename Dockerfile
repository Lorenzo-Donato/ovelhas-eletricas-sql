FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends cmake g++ libpq-dev libedit-dev make \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt .
COPY src/ src/
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF && cmake --build build --parallel

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libpq5 libedit2 nano vim-tiny \
    && rm -rf /var/lib/apt/lists/* \
    && useradd -U -M aprendiz && install -d -o aprendiz -g aprendiz /save
COPY --from=build /src/build/ovelhas /usr/local/bin/ovelhas
ENV LANG=C.UTF-8
USER aprendiz
ENTRYPOINT ["/usr/local/bin/ovelhas"]
