FROM gcc:latest

RUN apt-get update && apt-get install -y --no-install-recommends \
        libssl-dev openssl unzip zip \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY client.c verify_update.c client.crt client.key rootCA.crt /app/

RUN gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -O2 \
        -o /app/client /app/client.c -lssl -lcrypto \
    && gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -O2 \
        -o /app/verify_update /app/verify_update.c -lssl -lcrypto \
    && chmod 600 /app/client.key \
    && test ! -f /app/rootCA.key

CMD ["/bin/bash"]
