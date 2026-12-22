# Start Here: Securing an Embedded System

This file is the end-to-end runbook for the finished project. Follow Steps 1 through 7 in order. Each step maps to one or more of the 10 rubric criteria in [project_rubrics.md](project_rubrics.md).

The implementation is already in this repository. Use this guide to run, verify, and submit the project. Architecture diagrams and the self-run execute path live in [architecture.md](architecture.md).

## Prerequisites

- Docker Desktop running
- OpenSSL
- Bash

From the repository root:

```bash
docker version
```

Confirm both the client and server sections print version information. All commands below assume the current directory is the repository root unless a `cd` is shown.

Development login accounts used in Steps 3-5:

- `user` / `password`
- `admin` / `s3CretP4ssword`
- `superuser` / `h4rdc0d3d`

## Rubric map

| No. | Criterion | Step | Inspect | Run | Evidence |
|---|---|---|---|---|---|
| 1 | STRIDE threat model | 1 | [../threat_model.md](../threat_model.md) | Document review | Five assets, STRIDE tables |
| 2 | User role matrix | 2 | [../user_role_matrix.md](../user_role_matrix.md) | Document review | Three accounts, five functions |
| 3 | Secure password storage | 3 | [../starter/step3/](../starter/step3/) | Build and log in | `hashed_users.txt`, successful login |
| 4 | Buffer overflow protection | 4 | [../starter/step4/login.c](../starter/step4/login.c) | Long-input login | No crash, program still works |
| 5 | Login lockout | 4 | [../starter/step4/login.c](../starter/step4/login.c) | Three failed logins | 5-second lock, persisted counter |
| 6 | Disable legacy services | 5 | [../starter/step5/](../starter/step5/) | `nmap` / `netstat` | Ports 21, 23, 513 closed |
| 7 | Remove unnecessary code | 5 | [../starter/step5/login.c](../starter/step5/login.c) | Compile and log in | No debug/backdoor code |
| 8 | Secure TLS communication | 6 | [../starter/step6/](../starter/step6/) | Mutual TLS 1.3 | [../output.txt](../output.txt) |
| 9 | Secure software update | 7 | [../starter/step6/server/software_update.zip](../starter/step6/server/software_update.zip) | `unzip -l` | Binary, signature, checksum, certificate |
| 10 | Software update verification | 7 | [../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c) | Client download | Update accepted or rejected |

## Step 1: Threat model (rubric 1)

Open [../threat_model.md](../threat_model.md).

Confirm:

- At least three assets are identified. This project documents five: embedded device, central server, user credentials, device configuration, and software update package.
- Each asset has a STRIDE table covering Spoofing, Tampering, Repudiation, Information Disclosure, Denial of Service, and Elevation of Privilege.
- At least four STRIDE categories per asset include a threat and a mitigation.
- Categories without an applicable threat are marked N/A.

## Step 2: User role matrix (rubric 2)

Open [../user_role_matrix.md](../user_role_matrix.md).

Confirm:

- Three accounts: Device Operator, System Administrator, Data Viewer.
- At least four functions: view collected data, collect device data, change device configuration, update device software, disable devices.
- Permissions follow least privilege. Data Viewer can view data only. Device Operator can view and collect data. Only System Administrator can change configuration, update software, or disable devices.
- Each permission has a short rationale.

## Step 3: Password security (rubric 3)

Inspect:

- [../starter/step3/login.c](../starter/step3/login.c)
- [../starter/step3/hash_utils.c](../starter/step3/hash_utils.c)
- [../starter/step3/hash_utils.h](../starter/step3/hash_utils.h)
- [../starter/step3/generate_hashed_users.c](../starter/step3/generate_hashed_users.c)
- [../starter/step3/Dockerfile](../starter/step3/Dockerfile)
- [../starter/step3/start.sh](../starter/step3/start.sh)
- [../starter/step3/users.txt](../starter/step3/users.txt)

Confirm in the source:

- `login.c` has no hardcoded password and does not authenticate against plaintext `users.txt`.
- `users.txt` remains the development-only credential source.
- `start.sh` runs `generate_hashed_users` before login.
- `hashed_users.txt` records use `username:salt:hashed_password`.

Build and run:

```bash
cd project/starter/step3
docker build -t embedded-step3 .
docker run --rm -it embedded-step3
```

At the prompts, enter `user`, then `password`, then `exit`. Expected result: `Login successful!`

Optional non-interactive check:

```bash
docker run --rm embedded-step3 bash -lc '/app/generate_hashed_users && cat /app/hashed_users.txt && printf "user\npassword\nexit\n" | /app/login'
```

Automated check from the repository root:

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/test_password_security.sh
```

## Step 4: Buffer overflow and lockout (rubrics 4 and 5)

Inspect [../starter/step4/login.c](../starter/step4/login.c) and [../starter/step4/hash_utils.c](../starter/step4/hash_utils.c).

### Rubric 4: buffer overflow

The original login path used `scanf("%s")` for commands and unbounded `strcpy()` when reading credential files. The Step 4 starter `hash_utils.c` also copied a password into a salt-sized buffer. Those unsafe operations were replaced with larger buffers, `fgets()`, length checks, and guaranteed NUL termination.

Build and run:

```bash
cd project/starter/step4
docker build -t embedded-step4 .
docker run --rm -it embedded-step4
```

Verify:

- A long username is rejected with `Input is too long.` and does not crash.
- A long password is rejected the same way.
- After a successful login, a long command does not crash the program.
- Normal login with `user` / `password` still prints `Login successful!`

Automated check from the repository root:

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/test_buffer_overflow.sh
```

### Rubric 5: lockout

`hashed_users.txt` now stores `username:salt:hashed_password:counter:lockout_until`.

Verify:

1. Fail login for `user` once. The counter becomes `1`.
2. Fail again. The counter becomes `2`.
3. Fail a third time. The program prints `Account locked for 5 seconds.`
4. Try the correct password during the lockout. The attempt is rejected.
5. Wait five seconds and log in successfully. The counter resets to `0`.
6. Fail `admin` once and confirm the `user` counter is unchanged.

Inspect the persisted file inside the container:

```bash
docker run --rm embedded-step4 bash -lc '/app/generate_hashed_users && printf "user\nbad\n" | /app/login || true; cat /app/hashed_users.txt'
```

Automated check from the repository root:

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/test_login_lockout.sh
```

## Step 5: Hardening (rubrics 6 and 7)

Inspect:

- [../starter/step5/Dockerfile](../starter/step5/Dockerfile)
- [../starter/step5/telnetd](../starter/step5/telnetd)
- [../starter/step5/ftpd](../starter/step5/ftpd)
- [../starter/step5/rlogind](../starter/step5/rlogind)
- [../starter/step5/login.c](../starter/step5/login.c)
- [../step5_hardening_report.md](../step5_hardening_report.md)

### Rubric 6: disable legacy services

The original image enabled Telnet, FTP, and rlogin. Those services are now disabled in the xinetd configuration files, and the legacy packages are no longer installed.

```bash
cd project/starter/step5
docker build -t embedded-step5 .
docker rm -f embedded-step5 >/dev/null 2>&1 || true
docker run -d --name embedded-step5 embedded-step5 sleep infinity
docker exec embedded-step5 nmap -sT -p 21,23,513 localhost
docker exec embedded-step5 netstat -tulpn
docker exec embedded-step5 grep 'disable = yes' /etc/xinetd.d/telnet /etc/xinetd.d/ftp /etc/xinetd.d/rlogin
```

Expected scan result:

```text
21/tcp  closed ftp
23/tcp  closed telnet
513/tcp closed login
```

Baseline and final scan evidence is recorded in [../step5_hardening_report.md](../step5_hardening_report.md).

### Rubric 7: remove unnecessary code

Confirm [../starter/step5/login.c](../starter/step5/login.c) no longer contains:

- `debug_mode`
- `check_sensors`
- `compare_values`
- hardcoded `superuser` / `h4rdc0d3d`
- `scanf("%s")`

Then confirm login still works:

```bash
docker exec -i embedded-step5 bash -lc '/app/generate_hashed_users >/dev/null && printf "user\npassword\nexit\n" | /app/login'
```

Expected result: `Login successful!`

```bash
docker rm -f embedded-step5
cd "$(git rev-parse --show-toplevel)"
bash project/tests/test_service_hardening.sh
```

## Step 6: Secure communication (rubric 8)

Generate certificates and the update package first. The root CA private key stays in `project/starter/step6/certs/` and is not copied into the client or server images.

```bash
cd project/starter/step6
chmod +x generate_certs.sh package_update.sh
./generate_certs.sh
./package_update.sh

docker network rm embedded-net >/dev/null 2>&1 || true
docker network create embedded-net
docker build -t embedded-step6-server ./server
docker build -t embedded-step6-client ./client

docker rm -f server client >/dev/null 2>&1 || true
docker run -d --name server --hostname server --network embedded-net embedded-step6-server
docker run -d --name client --network embedded-net embedded-step6-client sleep infinity
docker exec client /app/client
```

Expected client result:

- `TLS handshake succeeded using TLSv1.3`
- `File received and saved as received_update.bin`
- `Update accepted: certificate, signature, and checksum verified.`

Capture the rubric evidence from inside the client container:

```bash
docker exec client sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key'
docker exec client sh -c 'cat received_update.bin | strings'
```

Confirm the `s_client` output shows:

- the server certificate for `CN=server`
- a completed TLS handshake
- `Protocol: TLSv1.3`
- `Verify return code: 0 (ok)`

Confirm `cat received_update.bin | strings` shows update package contents, including `SOFTWAREUPDATE` from the binary.

The submitted capture is [../output.txt](../output.txt). If certificates are regenerated, recapture `output.txt` with the two commands above.

Automated check from the repository root:

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/test_tls.sh
```

## Step 7: Secure software update (rubrics 9 and 10)

### Rubric 9: create the update archive

From `project/starter/step6`:

```bash
./package_update.sh
unzip -l server/software_update.zip
```

The archive stored on the server must contain:

- `software_update.bin`
- `software_update.sig`
- `checksum.txt`
- `software_update.crt`

The signature is produced with:

```bash
openssl dgst -sha256 -sign software_update.key -out software_update.sig software_update.bin
```

If `software_update.bin` changes, rerun `./package_update.sh` and rebuild the server image.

The update-signing private key stays on the server side and is not copied into the client image.

### Rubric 10: verify the update on the client

[../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c) accepts an update only when all of the following succeed:

1. `software_update.crt` is valid, unexpired, issued by `rootCA.crt`, and marked for code signing
2. the digital signature matches `software_update.bin`
3. the SHA-256 checksum matches `checksum.txt`

Otherwise the client prints a rejection message, returns a non-zero exit code, and does not install or execute the binary.

After `docker exec client /app/client`, verify manually:

```bash
docker exec client /app/verify_update /app/update_extracted /app/rootCA.crt
```

Expected result: `Update accepted: certificate, signature, and checksum verified.`

Automated positive and negative checks from the repository root:

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/test_software_update.sh
```

That script covers a valid update plus modified binary, invalid signature, invalid certificate, untrusted CA, incorrect checksum, and missing signature, checksum, or certificate.

## Full automated test run

From the repository root:

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/run_all.sh
```

Expected final line:

```text
All automated tests passed.
```

Recorded results: [../test_results.md](../test_results.md)

Compliance table: [../rubric_compliance_report.md](../rubric_compliance_report.md)

## Submission checklist

- [ ] Rubric 1: [../threat_model.md](../threat_model.md) has STRIDE tables for each asset
- [ ] Rubric 2: [../user_role_matrix.md](../user_role_matrix.md) has three accounts and at least four functions
- [ ] Rubric 3: Step 3 generates salted hashes and authenticates from `hashed_users.txt`
- [ ] Rubric 4: Step 4 rejects long input without crashing
- [ ] Rubric 5: Step 4 locks a user for 5 seconds after 3 failed attempts and persists the counter
- [ ] Rubric 6: Step 5 scans show Telnet, FTP, and rlogin closed
- [ ] Rubric 7: Step 5 `login.c` has no unused debug or backdoor code and still logs in
- [ ] Rubric 8: [../output.txt](../output.txt) contains client-container `s_client` output and `received_update.bin` strings
- [ ] Rubric 9: `software_update.zip` contains the binary, signature, checksum, and certificate
- [ ] Rubric 10: `verify_update.c` accepts a valid package and rejects failed verification

Required submission files:

- [../threat_model.md](../threat_model.md)
- [../user_role_matrix.md](../user_role_matrix.md)
- [../starter/step3/](../starter/step3/)
- [../starter/step4/](../starter/step4/)
- [../starter/step5/](../starter/step5/)
- [../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c)
- [../output.txt](../output.txt)
- `project/starter/step6/server/software_update.zip` after `./package_update.sh`

## Cleanup

```bash
docker rm -f server client embedded-step5 >/dev/null 2>&1 || true
docker network rm embedded-net >/dev/null 2>&1 || true
```

## Known limitations

- Password hashing uses salted SHA-256 for assignment compatibility. It is not a production password KDF such as Argon2id.
- The original Step 5 Dockerfile cannot install `rsh-server` or `proftpd` on current `gcc:latest` / Debian trixie. Baseline scans used the closest available legacy packages.
- Generated private keys are required to build the Step 6 images and are excluded from git by `.gitignore`. Run `./generate_certs.sh` before building those images.
