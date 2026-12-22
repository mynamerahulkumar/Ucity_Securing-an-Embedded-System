# Securing an Embedded System

This project hardens a simulated embedded-device environment. It covers threat modelling, least-privilege roles, salted password storage, input validation, login lockout, removal of legacy services, mutual TLS 1.3, and signed software-update verification.

## Architecture

Field devices authenticate local users, collect operational data, and download software updates from a central server.

1. Users authenticate against `hashed_users.txt`, which stores `username:salt:hash` or, after lockout is enabled, `username:salt:hash:counter:lockout_until`.
2. The login process rejects oversized input and locks a user for five seconds after three failed attempts.
3. Legacy Telnet, FTP, and rlogin services are disabled.
4. The update server and device client communicate with mutual TLS 1.3 on port 8443.
5. The client accepts an update only after certificate, signature, and checksum verification succeed.

Diagrams, module maps, and the self-run execute path are in [docs/architecture.md](docs/architecture.md).

## Technology stack

- C
- OpenSSL
- Bash
- Docker
- Markdown

## Project structure

```text
project/
├── README.md
├── threat_model.md
├── user_role_matrix.md
├── step5_hardening_report.md
├── output.txt
├── test_results.md
├── rubric_compliance_report.md
├── tests/
└── starter/
    ├── step3/   password hashing and login
    ├── step4/   overflow protection and lockout
    ├── step5/   service and code hardening
    └── step6/   TLS client/server and update verification
```

## Prerequisites

- Docker Desktop
- OpenSSL
- Bash

Confirm Docker is running:

```bash
docker version
```

## Step 1: Threat model

See [threat_model.md](threat_model.md). The model covers the embedded device, central server, user credentials, device configuration, and software update package. Each asset has a STRIDE table with threats and mitigations.

## Step 2: User role matrix

See [user_role_matrix.md](user_role_matrix.md). Device Operator, System Administrator, and Data Viewer are assigned only the functions required by least privilege.

## Step 3: Password security

Hardcoded and plaintext authentication were removed from [starter/step3/login.c](starter/step3/login.c). `users.txt` remains a development-only source file. [starter/step3/generate_hashed_users.c](starter/step3/generate_hashed_users.c) creates a unique 16-byte salt with `RAND_bytes()` and writes `hashed_users.txt`.

`login.c` reads the stored salt and hash, hashes the entered password with that salt, and authenticates only when the hashes match.

SHA-256 is used because the assignment supplies a SHA-256 hashing utility. Salted SHA-256 is acceptable for this project, but it is not a production password KDF such as Argon2id.

```bash
cd project/starter/step3
docker build -t embedded-step3 .
docker run --rm -it embedded-step3
```

Default development accounts:

- `user` / `password`
- `admin` / `s3CretP4ssword`
- `superuser` / `h4rdc0d3d`

## Step 4: Buffer overflow and lockout

The original login flow used `scanf("%s")` for commands and unbounded `strcpy()` when reading credential files. The Step 4 `hash_utils.c` starter also copied a password into a salt-sized buffer. Those issues are fixed in [starter/step4/login.c](starter/step4/login.c) with larger buffers, `fgets()`, length checks, and guaranteed NUL termination.

Lockout rules:

- each user has an independent failed-attempt counter
- three failures lock that user for five seconds
- the counter and lockout timestamp are persisted after every attempt
- a successful login resets only that user's counter

```bash
cd project/starter/step4
docker build -t embedded-step4 .
docker run --rm -it embedded-step4
```

## Step 5: Hardening

Legacy Telnet, FTP, and rlogin services were identified and disabled. Debug-only and unreachable code was removed from the login program. Scan evidence is in [step5_hardening_report.md](step5_hardening_report.md).

```bash
cd project/starter/step5
docker build -t embedded-step5 .
docker run --rm -it embedded-step5
```

Inside a running container:

```bash
nmap -sT -p 21,23,513 localhost
netstat -tulpn
```

## Step 6: Secure communication

Generate certificates, then build the TLS server and client. The root CA private key stays in `starter/step6/certs/` and is not copied into either image.

```bash
cd project/starter/step6
./generate_certs.sh
./package_update.sh

docker network create embedded-net
docker build -t embedded-step6-server ./server
docker build -t embedded-step6-client ./client

docker run -d --name server --hostname server --network embedded-net embedded-step6-server
docker run -d --name client --network embedded-net embedded-step6-client sleep infinity
docker exec client /app/client
```

Capture the required TLS evidence from inside the client container:

```bash
docker exec client sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key'
docker exec client sh -c 'cat received_update.bin | strings'
```

The captured output is stored in [output.txt](output.txt).

## Step 7: Secure software update

`package_update.sh` creates `software_update.zip` containing:

- `software_update.bin`
- `software_update.sig`
- `checksum.txt`
- `software_update.crt`

The signature is created with:

```bash
openssl dgst -sha256 -sign software_update.key -out software_update.sig software_update.bin
```

If `software_update.bin` changes, regenerate the archive:

```bash
cd project/starter/step6
./package_update.sh
docker build -t embedded-step6-server ./server
```

The client extracts the archive and runs [starter/step6/client/verify_update.c](starter/step6/client/verify_update.c). The update is accepted only when:

1. `software_update.crt` is valid, unexpired, issued by the root CA, and marked for code signing
2. the digital signature matches `software_update.bin`
3. the SHA-256 checksum matches `checksum.txt`

Otherwise the client rejects the update and does not install or execute the binary.

## Testing

```bash
cd project/tests
./run_all.sh
```

Individual scripts:

- [tests/test_password_security.sh](tests/test_password_security.sh)
- [tests/test_buffer_overflow.sh](tests/test_buffer_overflow.sh)
- [tests/test_login_lockout.sh](tests/test_login_lockout.sh)
- [tests/test_service_hardening.sh](tests/test_service_hardening.sh)
- [tests/test_tls.sh](tests/test_tls.sh)
- [tests/test_software_update.sh](tests/test_software_update.sh)

Observed results are recorded in [test_results.md](test_results.md). Rubric status is recorded in [rubric_compliance_report.md](rubric_compliance_report.md).

## Expected outputs

- Step 3/4/5 login prints `Login successful!` for valid credentials.
- Three failed logins print `Account locked for 5 seconds.`
- Hardened Step 5 scans show ports 21, 23, and 513 closed.
- TLS output shows `Protocol: TLSv1.3` and `Verify return code: 0 (ok)`.
- `verify_update` prints `Update accepted: certificate, signature, and checksum verified.`

## Security considerations

- Credential files are written with mode `0600`.
- Passwords and hashes are not logged.
- TLS certificate verification is required; hostname `server` is checked.
- Update signing keys are not distributed to the client.
- SHA-256 password hashing is assignment-compatible, not production-grade password storage.

## Known limitations

- The original Step 5 Dockerfile cannot install `rsh-server` or `proftpd` on current `gcc:latest` / Debian trixie. Baseline scans therefore used the closest available legacy packages.
- Password hashing uses salted SHA-256 rather than Argon2id.
- The login application is a console program, not a full multi-user device OS.
- Generated private keys are required at image build time and are excluded from git by `.gitignore`.

## Cleanup

```bash
docker rm -f server client >/dev/null 2>&1 || true
docker network rm embedded-net >/dev/null 2>&1 || true
```
