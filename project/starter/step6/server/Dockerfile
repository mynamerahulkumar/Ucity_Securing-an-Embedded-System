FROM gcc:latest

RUN apt-get update && apt-get install -y --no-install-recommends \
        libssl-dev openssl zip unzip \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY server.c start.sh software_update.bin software_update.zip \
     server.crt server.key rootCA.crt /app/

RUN gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -O2 \
        -o /app/server /app/server.c -lssl -lcrypto \
    && chmod +x /app/start.sh \
    && chmod 600 /app/server.key \
    && test ! -f /app/rootCA.key

CMD ["/bin/bash", "/app/start.sh"]
