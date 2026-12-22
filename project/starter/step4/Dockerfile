FROM gcc:latest

RUN apt-get update && apt-get install -y --no-install-recommends libssl-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY login.c /app/
COPY start.sh /app/
COPY users.txt /app/
COPY hash_utils.c /app/
COPY hash_utils.h /app/
COPY generate_hashed_users.c /app/

RUN gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -D_FORTIFY_SOURCE=2 -O2 \
        /app/login.c /app/hash_utils.c -o /app/login -lssl -lcrypto \
    && gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -D_FORTIFY_SOURCE=2 -O2 \
        /app/generate_hashed_users.c /app/hash_utils.c -o /app/generate_hashed_users -lssl -lcrypto \
    && chmod +x /app/start.sh \
    && chmod 600 /app/users.txt

CMD ["/bin/bash", "/app/start.sh"]
