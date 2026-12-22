# Architecture: Securing an Embedded System

This file explains how the finished project is structured and how to run it yourself from start to finish. It covers all 10 rubric criteria in [project_rubrics.md](project_rubrics.md).

The implementation is already in this repository. Use this document to understand the architecture, then execute the steps below.

Related guides:

- [start.md](start.md) is the full runbook
- [manual_verification.md](manual_verification.md) is the hands-on checklist after a run

## 1. System purpose

The project hardens a simulated embedded-device environment in two runtime worlds:

1. **Local login hardening** in `project/starter/step3`, `step4`, and `step5`. Users authenticate against salted hashes, oversized input is rejected, repeated failures lock the account, and legacy network services are disabled.
2. **Secure software updates** in `project/starter/step6`. A device client downloads a signed ZIP from an update server over mutual TLS 1.3, then accepts the package only after certificate, signature, and checksum checks succeed.

People interact with the system through three roles defined in [../user_role_matrix.md](../user_role_matrix.md): Device Operator, System Administrator, and Data Viewer. Threats and mitigations are recorded in [../threat_model.md](../threat_model.md).

## 2. Folder map

```text
.
├── .gitignore
└── project/
    ├── README.md
    ├── threat_model.md              rubric 1
    ├── user_role_matrix.md          rubric 2
    ├── step5_hardening_report.md
    ├── output.txt                   rubric 8 evidence
    ├── test_results.md
    ├── rubric_compliance_report.md
    ├── docs/
    │   ├── architecture.md          this file
    │   ├── start.md
    │   ├── manual_verification.md
    │   ├── project_requirements.md
    │   └── project_rubrics.md
    ├── tests/                       automated checks for rubrics 3-10
    └── starter/
        ├── step3/                   salted hashes and login
        ├── step4/                   overflow protection and lockout
        ├── step5/                   service and code hardening
        └── step6/
            ├── generate_certs.sh
            ├── package_update.sh
            ├── certs/               generated CA and leaf material
            ├── server/              TLS server and software_update.zip
            └── client/              TLS client and verify_update
```

## 3. Project architecture

Field devices authenticate local users, collect operational data, and download software updates from a central server.

```mermaid
flowchart LR
  User[LocalUser] --> Login[login]
  Login --> HashStore[hashed_users.txt]
  Operator[DeviceOperator] --> Device[EmbeddedDevice]
  Admin[SystemAdministrator] --> Device
  Viewer[DataViewer] --> Device
  Device --> Client[TLSClient]
  Client -->|"mutual TLS 1.3 :8443"| Server[UpdateServer]
  Server --> Zip[software_update.zip]
  CA[RootCA] --> Server
  CA --> Client
  Client --> Verify[verify_update]
```

### Trust boundaries

| Location | What lives there | What must not live there |
|---|---|---|
| `project/starter/step6/certs/` | Root CA key and certificate, leaf keys, CSRs | Nothing from this directory is copied wholesale into images |
| Server image | `server.crt`, `server.key`, `rootCA.crt`, `software_update.zip`, `software_update.bin` | `rootCA.key`, client private key |
| Client image | `client.crt`, `client.key`, `rootCA.crt`, `verify_update` | `rootCA.key`, `software_update.key`, server private key |
| Signing host | `software_update.key` used by `package_update.sh` | Client containers |

`generate_certs.sh` copies only the files each role needs. The Dockerfiles also fail the build if `rootCA.key` is present.

### Runtime networks

- Step 3, 4, and 5 run as standalone login containers.
- Step 6 uses Docker network `embedded-net`. The server container hostname is `server` and listens on port `8443`. The client connects to `server:8443` and checks that hostname.

## 4. Code architecture

### Login modules

```mermaid
flowchart TD
  StartSh[start.sh] --> GenHash[generate_hashed_users]
  UsersTxt[users.txt] --> GenHash
  GenHash --> HashUtils[hash_utils]
  GenHash --> HashStore[hashed_users.txt]
  LoginC[login.c] --> HashUtils
  LoginC --> HashStore
  HashUtils --> Salt["RAND_bytes 16-byte salt"]
  HashUtils --> Digest["SHA-256 salt plus password"]
```

| File | Role |
|---|---|
| [../starter/step3/users.txt](../starter/step3/users.txt) | Development-only plaintext source. Login never authenticates against this file. |
| [../starter/step3/generate_hashed_users.c](../starter/step3/generate_hashed_users.c) | Reads `users.txt`, generates a unique salt per user, writes `hashed_users.txt`. |
| [../starter/step3/hash_utils.c](../starter/step3/hash_utils.c) | Salt generation, hex conversion, SHA-256 hashing, constant-time compare. |
| [../starter/step3/login.c](../starter/step3/login.c) | Reads `username:salt:hash`, hashes the entered password with the stored salt, authenticates on match. |
| [../starter/step4/login.c](../starter/step4/login.c) | Adds bounded `fgets()` input and persisted lockout. |
| [../starter/step5/login.c](../starter/step5/login.c) | Same hardened login with debug and backdoor code removed. |

Step 3 credential records:

```text
username:salt:hashed_password
```

Step 4 and Step 5 credential records:

```text
username:salt:hashed_password:counter:lockout_until
```

SHA-256 is used because the assignment supplies a SHA-256 hashing utility. Salted SHA-256 is acceptable for this project. It is not a production password KDF such as Argon2id.

### Login and lockout sequence

```mermaid
sequenceDiagram
  participant User
  participant Login as login.c
  participant Store as hashed_users.txt

  User->>Login: username and password
  Login->>Store: load salt, hash, counter, lockout_until
  alt account is locked
    Login-->>User: Account locked. Try again later.
  else password matches
    Login->>Store: counter = 0
    Login-->>User: Login successful!
  else password fails
    Login->>Store: increment counter
    alt counter reaches 3
      Login->>Store: lockout_until = now plus 5 seconds
      Login-->>User: Account locked for 5 seconds.
    else
      Login-->>User: Login failed.
    end
  end
```

Input handling in Step 4 and Step 5:

- username, password, and command buffers are bounded
- `fgets()` replaces `scanf("%s")`
- oversized input prints `Input is too long.` and does not crash the process
- credential-file updates are written atomically

### TLS and update modules

```mermaid
flowchart TD
  GenCerts[generate_certs.sh] --> CertsDir[certs]
  CertsDir --> ServerFiles[server cert key rootCA]
  CertsDir --> ClientFiles[client cert key rootCA]
  CertsDir --> SignKey[software_update.key]
  Bin[software_update.bin] --> Package[package_update.sh]
  SignKey --> Package
  Package --> Zip[software_update.zip]
  Zip --> ServerC[server.c]
  ServerC -->|"TLS 1.3"| ClientC[client.c]
  ClientC --> Received[received_update.bin]
  Received --> Extract[update_extracted]
  Extract --> VerifyC[verify_update.c]
  VerifyC --> Accept[Update accepted]
  VerifyC --> Reject[Update rejected]
```

| File | Role |
|---|---|
| [../starter/step6/generate_certs.sh](../starter/step6/generate_certs.sh) | Creates the root CA, then server, client, and software-update certificates with separate extended key usages. |
| [../starter/step6/package_update.sh](../starter/step6/package_update.sh) | Signs `software_update.bin`, writes `checksum.txt`, and builds `software_update.zip`. |
| [../starter/step6/server/server.c](../starter/step6/server/server.c) | Mutual TLS 1.3 server on port 8443. Requires a client certificate, then sends the ZIP. |
| [../starter/step6/client/client.c](../starter/step6/client/client.c) | Mutual TLS 1.3 client. Verifies the server certificate and hostname `server`, saves the ZIP, extracts it, then runs `verify_update`. |
| [../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c) | Checks the update certificate, digital signature, and SHA-256 checksum. Rejects the update if any check fails. |

`software_update.zip` must contain:

- `software_update.bin`
- `software_update.sig`
- `checksum.txt`
- `software_update.crt`

### TLS download and verification sequence

```mermaid
sequenceDiagram
  participant Client as client.c
  participant Server as server.c
  participant Verify as verify_update.c

  Client->>Server: TLS 1.3 handshake with client certificate
  Server-->>Client: server certificate CN=server
  Client->>Client: verify chain, hostname, TLS 1.3
  Server->>Client: software_update.zip
  Client->>Client: save received_update.bin and unzip
  Client->>Verify: extracted directory and rootCA.crt
  Verify->>Verify: certificate, signature, checksum
  alt all checks pass
    Verify-->>Client: Update accepted
  else any check fails
    Verify-->>Client: Update rejected
  end
```

TLS protects the transfer. It is not treated as proof that the payload is authentic. The client still verifies the update certificate, signature, and checksum.

## 5. Rubric-to-code map

| No. | Criterion | Inspect | Run | Evidence |
|---|---|---|---|---|
| 1 | STRIDE threat model | [../threat_model.md](../threat_model.md) | Document review | Five assets, STRIDE tables |
| 2 | User role matrix | [../user_role_matrix.md](../user_role_matrix.md) | Document review | Three accounts, five functions |
| 3 | Secure password storage | [../starter/step3/](../starter/step3/) | Build and log in | `hashed_users.txt`, `Login successful!` |
| 4 | Buffer overflow protection | [../starter/step4/login.c](../starter/step4/login.c) | Long-input login | No crash, program still works |
| 5 | Login lockout | [../starter/step4/login.c](../starter/step4/login.c) | Three failed logins | 5-second lock, persisted counter |
| 6 | Disable legacy services | [../starter/step5/](../starter/step5/) | `nmap` / `netstat` | Ports 21, 23, 513 closed |
| 7 | Remove unnecessary code | [../starter/step5/login.c](../starter/step5/login.c) | Compile and log in | No debug or backdoor code |
| 8 | Secure TLS communication | [../starter/step6/](../starter/step6/) | Mutual TLS 1.3 | [../output.txt](../output.txt) |
| 9 | Secure software update | [../starter/step6/server/software_update.zip](../starter/step6/server/software_update.zip) | `unzip -l` | Binary, signature, checksum, certificate |
| 10 | Software update verification | [../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c) | Client download | Update accepted or rejected |

## 6. Execute the project yourself

Follow these steps in order. All commands assume you start from the repository root unless a `cd` is shown.

Development login accounts:

- `user` / `password`
- `admin` / `s3CretP4ssword`
- `superuser` / `h4rdc0d3d`

### Step 0: Prerequisites

```bash
cd "$(git rev-parse --show-toplevel)"
docker version
```

Confirm Docker Desktop is running and both the client and server sections print version information. You also need OpenSSL and Bash.

### Step 1: Threat model (rubric 1)

Open [../threat_model.md](../threat_model.md).

Confirm:

- at least three assets are identified (this project documents five)
- each asset has a STRIDE table
- at least four STRIDE categories per asset include a threat and a mitigation
- categories without an applicable threat are marked N/A

### Step 2: User role matrix (rubric 2)

Open [../user_role_matrix.md](../user_role_matrix.md).

Confirm:

- three accounts: Device Operator, System Administrator, Data Viewer
- at least four functions
- Data Viewer can view collected data only
- Device Operator can view and collect data
- only System Administrator can change configuration, update software, or disable devices

### Step 3: Password security (rubric 3)

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step3"
docker build -t embedded-step3 .
docker run --rm -it embedded-step3
```

Enter `user`, then `password`, then `exit`. Expected result: `Login successful!`

After `exit`, `start.sh` starts login again. Press `Ctrl+C` to stop the container.

Optional non-interactive check:

```bash
docker run --rm embedded-step3 bash -lc '/app/generate_hashed_users && cat /app/hashed_users.txt && printf "user\npassword\nexit\n" | /app/login'
```

`hashed_users.txt` records must use `username:salt:hashed_password`, with a different salt for each user.

### Step 4: Buffer overflow (rubric 4)

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step4"
docker build -t embedded-step4 .
docker run --rm -it embedded-step4
```

Use a string longer than 64 characters, for example:

```text
aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
```

Verify in one session:

1. A long username prints `Input is too long.` and does not crash.
2. `user` plus a long password prints `Input is too long.` and does not crash.
3. `user` / `password` prints `Login successful!`.
4. A long command after login prints `Input is too long.` and does not crash.
5. Enter `exit`, then press `Ctrl+C`.

### Step 5: Lockout (rubric 5)

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step4"
docker run --rm -it embedded-step4
```

1. Fail login for `user` twice. Expected: `Login failed.`
2. Fail a third time. Expected: `Account locked for 5 seconds.`
3. Immediately try `user` / `password`. Expected: `Account locked. Try again later.`
4. Wait 5 seconds and log in with `user` / `password`. Expected: `Login successful!`
5. Enter `exit`, then press `Ctrl+C`.

Inspect the persisted file:

```bash
docker run --rm embedded-step4 bash -lc '/app/generate_hashed_users && printf "user\nbad\n" | /app/login || true; cat /app/hashed_users.txt'
```

Expected format: `username:salt:hashed_password:counter:lockout_until`.

### Step 6: Disable legacy services (rubric 6)

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step5"
docker build -t embedded-step5 .
docker rm -f embedded-step5 >/dev/null 2>&1 || true
docker run -d --name embedded-step5 embedded-step5 sleep infinity
docker exec embedded-step5 nmap -sT -p 21,23,513 localhost
docker exec embedded-step5 netstat -tulpn
```

Expected `nmap` result:

```text
21/tcp  closed ftp
23/tcp  closed telnet
513/tcp closed login
```

Leave `embedded-step5` running for the next step.

### Step 7: Remove unnecessary code (rubric 7)

Open [../starter/step5/login.c](../starter/step5/login.c). Confirm it no longer contains `debug_mode`, `check_sensors`, `compare_values`, hardcoded `superuser` / `h4rdc0d3d`, or `scanf("%s")`.

Then confirm login still works:

```bash
docker exec -i embedded-step5 bash -lc '/app/generate_hashed_users >/dev/null && printf "user\npassword\nexit\n" | /app/login'
docker rm -f embedded-step5
```

Expected result: `Login successful!`

### Step 8: Secure communication (rubric 8)

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step6"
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

```text
TLS handshake succeeded using TLSv1.3
File received and saved as received_update.bin
Update accepted: certificate, signature, and checksum verified.
```

Capture the rubric evidence from inside the client container:

```bash
docker exec client sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key'
docker exec client sh -c 'cat received_update.bin | strings'
```

Confirm the `s_client` output shows `CN=server`, `Protocol: TLSv1.3`, and `Verify return code: 0 (ok)`. Confirm the strings output includes `SOFTWAREUPDATE`.

If certificates were regenerated, recapture [../output.txt](../output.txt):

```bash
cd "$(git rev-parse --show-toplevel)"
{
  echo '===== openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key ====='
  docker exec client sh -c 'echo | openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key'
  echo
  echo '===== cat received_update.bin | strings ====='
  docker exec client sh -c 'cat received_update.bin | strings'
} > project/output.txt
```

Leave `server` and `client` running for the next two steps.

### Step 9: Software update archive (rubric 9)

```bash
cd "$(git rev-parse --show-toplevel)/project/starter/step6"
unzip -l server/software_update.zip
```

The archive must contain `software_update.bin`, `software_update.sig`, `checksum.txt`, and `software_update.crt`.

### Step 10: Verify the update (rubric 10)

```bash
docker exec client /app/verify_update /app/update_extracted /app/rootCA.crt
```

Expected result: `Update accepted: certificate, signature, and checksum verified.`

Open [../starter/step6/client/verify_update.c](../starter/step6/client/verify_update.c) and confirm it verifies the certificate, signature, and checksum, and rejects the update if any check fails.

### Optional automated suite

```bash
cd "$(git rev-parse --show-toplevel)"
bash project/tests/run_all.sh
```

Expected final line: `All automated tests passed.`

If that suite regenerates certificates, recapture `project/output.txt` with the commands in Step 8.

### Cleanup

```bash
docker rm -f server client embedded-step5 >/dev/null 2>&1 || true
docker network rm embedded-net >/dev/null 2>&1 || true
```

After you finish, tick the PASS/FAIL table in [manual_verification.md](manual_verification.md).

## 7. Generated files and git

These files are created at runtime or by the Step 6 scripts. They are excluded from git by [.gitignore](../../.gitignore):

- private keys, CSRs, and the `certs/` directory
- generated public certificate copies in `step6/client/` and `step6/server/`
- `hashed_users.txt`
- `software_update.zip`, signatures, checksums, and extracted updates
- compiled binaries

Keep these in the repository:

- source, Dockerfiles, scripts, docs, and tests
- `users.txt` development credentials
- `project/starter/step6/server/software_update.bin`
- `project/output.txt` after a live TLS capture

On a fresh clone, run `./generate_certs.sh` and `./package_update.sh` before building the Step 6 images.
