FROM gcc:latest

# Install only the tools needed to build and verify the login application.
# Legacy services (telnetd, FTP, rlogin) are intentionally omitted.
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential libssl-dev net-tools nmap \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY login.c /app/
COPY users.txt /app/
COPY start.sh /app/
COPY hash_utils.c /app/
COPY hash_utils.h /app/
COPY generate_hashed_users.c /app/

RUN gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -D_FORTIFY_SOURCE=2 -O2 \
        /app/login.c /app/hash_utils.c -o /app/login -lssl -lcrypto \
    && gcc -Wall -Wextra -Wpedantic -fstack-protector-strong -D_FORTIFY_SOURCE=2 -O2 \
        /app/generate_hashed_users.c /app/hash_utils.c -o /app/generate_hashed_users -lssl -lcrypto \
    && chmod +x /app/start.sh \
    && chmod 600 /app/users.txt

# Keep disabled service definitions in the image for configuration review,
# but do not start xinetd or any legacy daemon.
COPY xinetd.conf /etc/xinetd.conf
COPY telnetd /etc/xinetd.d/telnet
COPY ftpd /etc/xinetd.d/ftp
COPY rlogind /etc/xinetd.d/rlogin

CMD ["/bin/bash", "/app/start.sh"]
