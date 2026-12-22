# Test Results

All tests were executed on Docker Desktop 4.103.0 / engine 29.10.2 (`linux/arm64`) on 2026-12-22.

Command used for the full suite:

```bash
cd project/tests
./run_all.sh
```

The suite completed with `All automated tests passed.`

## Password security

| Test ID | Objective | Execution command | Expected result | Actual result | Status |
|---|---|---|---|---|---|
| P1 | `hashed_users.txt` uses salted hashes and unique salts | `./test_password_security.sh` | Records match `username:salt:hash`; salts differ | `user`, `admin`, and `superuser` records used 32-hex salts and 64-hex hashes; salts differed | PASS |
| P2 | Correct username and password authenticate | `printf 'user\npassword\nexit\n' \| /app/login` | `Login successful!` | `Login successful!` | PASS |
| P3 | Incorrect password is rejected | `printf 'user\nwrong\n' \| /app/login` | `Login failed.` | `Login failed.` | PASS |
| P4 | Unknown username is rejected | `printf 'nobody\npassword\n' \| /app/login` | `Login failed.` | `Login failed.` | PASS |
| P5 | Multiple users authenticate | admin and superuser logins | Both succeed | Both printed `Login successful!` | PASS |
| P6 | Hardcoded password removed | `grep h4rdc0d3d starter/step3/login.c` | No match | No match | PASS |
| P7 | Missing credential file is handled | login without `hashed_users.txt` | Error, no crash | `Could not open credential store.` | PASS |
| P8 | Malformed records are ignored | append `badline` then valid login | Valid login still works | `Login successful!` | PASS |

## Buffer overflow

| Test ID | Objective | Execution command | Expected result | Actual result | Status |
|---|---|---|---|---|---|
| B1 | Long username does not crash | 200-character username | Safe rejection | `Input is too long.` / `Login failed.` | PASS |
| B2 | Long password does not crash | 200-character password | Safe rejection | `Input is too long.` / `Login failed.` | PASS |
| B3 | Long command does not crash | valid login plus 200-character command | Program remains functional | `Login successful!` and no crash | PASS |
| B4 | Normal login still works | valid credentials | `Login successful!` | `Login successful!` | PASS |
| B5 | Unsafe `scanf("%s")` removed | source review | `fgets` used, `scanf("%s")` absent | Confirmed | PASS |

Original vulnerability note: the starter login used `scanf("%s", command)` with a 50-byte buffer, and the Step 4 starter `hash_utils.c` copied a password into `char salted_password[SALT_LENGTH]`. Both were replaced with bounded handling.

## Login lockout

| Test ID | Objective | Execution command | Expected result | Actual result | Status |
|---|---|---|---|---|---|
| L1 | First failure sets counter to 1 | one bad login for `user` | counter = 1 | counter = 1 | PASS |
| L2 | Second failure sets counter to 2 | second bad login | counter = 2 | counter = 2 | PASS |
| L3 | Third failure locks the user | third bad login | lockout message, counter = 3 | `Account locked for 5 seconds.` | PASS |
| L4 | Attempt during lockout is rejected | valid password during lockout | rejected | `Account locked. Try again later.` | PASS |
| L5 | Counters are independent | fail `admin` once | admin = 1, user remains 3 | Confirmed | PASS |
| L6 | Lockout survives process restart | new login process during lockout | still locked | `Account locked. Try again later.` | PASS |
| L7 | Login works after 5 seconds and resets counter | wait 6 seconds, valid login | success, counter = 0 | `Login successful!`, counter = 0 | PASS |

## Service hardening

| Test ID | Objective | Execution command | Expected result | Actual result | Status |
|---|---|---|---|---|---|
| H1 | Legacy ports closed | `nmap -sT -p 21,23,513 localhost` | all closed | 21, 23, and 513 closed | PASS |
| H2 | No legacy listeners | `netstat -tulpn` | no 21/23/513 listeners | no listening sockets | PASS |
| H3 | Configs disabled | grep `disable = yes` | all three disabled | Confirmed | PASS |
| H4 | Login still works | valid login in Step 5 container | success | `Login successful!` | PASS |
| H5 | Unnecessary code removed | source review | no debug/backdoor/`scanf` | Confirmed | PASS |

Baseline scan before hardening showed FTP 21 and Telnet 23 open. Details are in [step5_hardening_report.md](step5_hardening_report.md).

## TLS communication

| Test ID | Objective | Execution command | Expected result | Actual result | Status |
|---|---|---|---|---|---|
| T1 | Mutual TLS 1.3 download and verification | `/app/client` | TLSv1.3 and accepted update | `TLS handshake succeeded using TLSv1.3` and `Update accepted` | PASS |
| T2 | `openssl s_client` evidence | rubric `s_client` command in client container | TLS 1.3, verify OK, server CN | `Protocol: TLSv1.3`, `Verify return code: 0 (ok)`, `CN=server` | PASS |
| T3 | CA private key not in containers | `test -f /app/rootCA.key` | absent | absent on client and server | PASS |
| T4 | Client certificate required | `s_client` without client cert | server rejects | `peer did not return a certificate` | PASS |

Genuine command output is stored in [output.txt](output.txt).

## Software update verification

| Test ID | Objective | Execution command | Expected result | Actual result | Status |
|---|---|---|---|---|---|
| U1 | Valid update accepted | `verify_update /tmp/valid /app/rootCA.crt` | accept, exit 0 | `Update accepted` | PASS |
| U2 | Modified binary rejected | append byte to binary | reject | signature verification failed | PASS |
| U3 | Invalid signature rejected | append byte to signature | reject | signature verification failed | PASS |
| U4 | Invalid certificate rejected | replace cert with text | reject | unable to parse certificate files | PASS |
| U5 | Untrusted CA rejected | verify with a different CA | reject | certificate not trusted by the root CA | PASS |
| U6 | Incorrect checksum rejected | replace checksum | reject | checksum mismatch | PASS |
| U7 | Missing signature rejected | delete `.sig` | reject | missing software update signature | PASS |
| U8 | Missing checksum rejected | delete `checksum.txt` | reject | missing checksum file | PASS |
| U9 | Missing certificate rejected | delete `software_update.crt` | reject | missing software-update certificate | PASS |
| U10 | Archive contents | `unzip -l software_update.zip` | bin, sig, checksum, cert | all four files present | PASS |
