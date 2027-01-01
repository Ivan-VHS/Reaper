FROM debian:bookworm-slim AS build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build pkg-config libsqlite3-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B /build -G Ninja \
    -DREAPER_ENABLE_SQLITE=ON \
    -DREAPER_BUILD_TESTS=ON \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/opt/reaper-web
RUN cmake --build /build --parallel \
    --target reaper-web-native reaper-web-native-example reaper-web-native-tests reaper-database-tests
RUN ctest --test-dir /build --output-on-failure \
    -R 'native-(database|web-runtime-sessions-and-sockets|http-request-line-and-head)'
RUN cmake --install /build --component reaper-web

FROM debian:bookworm-slim AS runtime
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    libsqlite3-0 sqlite3 curl ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd --system --gid 10001 reaper \
    && useradd --system --uid 10001 --gid 10001 --home-dir /var/lib/reaper-web --shell /usr/sbin/nologin reaper \
    && install -d -o reaper -g reaper -m 0700 /var/lib/reaper-web
COPY --from=build /opt/reaper-web /opt/reaper-web
COPY deploy/native-web/backup.sh /usr/local/bin/reaper-web-backup
RUN chmod 0755 /usr/local/bin/reaper-web-backup
ENV LD_LIBRARY_PATH=/opt/reaper-web/lib
ENV REAPER_WEB_BEARER_TOKEN=
WORKDIR /var/lib/reaper-web
USER reaper:reaper
EXPOSE 8080
HEALTHCHECK --interval=30s --timeout=5s --retries=3 CMD curl --fail --silent http://127.0.0.1:8080/healthz || exit 1
ENTRYPOINT ["/opt/reaper-web/bin/reaper-web-native"]
CMD ["--app", "/opt/reaper-web/lib/reaper/web/reaper-web-example.so", "--database", "/var/lib/reaper-web/app.sqlite3", "--bind", "127.0.0.1", "--port", "8080", "--workers", "8"]
