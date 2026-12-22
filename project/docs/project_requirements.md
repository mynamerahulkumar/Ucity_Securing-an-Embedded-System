# Cursor Agent Prompt: Complete Securing an Embedded System – End-to-End Implementation

## 1. Project Objective

Act as a Senior Embedded Systems Security Engineer, C Developer, Linux Security Engineer, Docker Engineer and QA Automation Engineer.

Your task is to complete the Udacity project:

**Securing an Embedded System**

Repository:
https://github.com/mynamerahulkumar/Ucity_Securing-an-Embedded-System

Implement the complete project from Step 1 to Step 7, following the project instructions and all 10 rubric criteria.

This is not a demonstration or documentation-only task. You must implement actual working C programs, security controls, Docker configurations, cryptographic certificates, TLS communication, software-update verification, and automated tests.

The final implementation must be functional, testable, secure, and suitable for Udacity project submission.

## 2. Mandatory Instructions

Before writing code:

1. Inspect the entire existing project.
2. Read all available README.md files.
3. Read every existing C source file, header, Dockerfile, shell script and configuration file.
4. If the original Udacity project instruction PDF is available in the workspace, read it completely.
5. Follow the 10 rubric criteria provided below.
6. Understand dependencies between Steps 1–7.
7. Preserve the existing starter folder structure.
8. Do not unnecessarily rename or delete existing files.
9. Reuse existing code where appropriate, improving it instead of replacing everything without reason.
10. Implement missing files and functionality.
11. Never claim that a feature is implemented or tested unless it actually works.

If a starter implementation is incomplete, fix it.

If an existing implementation is insecure, replace the insecure implementation.

If an implementation requires additional dependencies, document and install them through the Dockerfile.

Do not stop after creating files. Compile, execute, test and validate the implementation.

---

# 3. Existing Project Structure

The existing project has the following structure:

project/
│
├── starter/
│   │
│   ├── step3/
│   │   ├── Dockerfile
│   │   ├── generate_hashed_users.c
│   │   ├── hash_utils.c
│   │   ├── hash_utils.h
│   │   ├── login.c
│   │   ├── start.sh
│   │   └── users.txt
│   │
│   ├── step4/
│   │   ├── Dockerfile
│   │   ├── generate_hashed_users.c
│   │   ├── hash_utils.c
│   │   ├── hash_utils.h
│   │   ├── start.sh
│   │   └── users.txt
│   │
│   ├── step5/
│   │   ├── Dockerfile
│   │   ├── ftpd
│   │   ├── login.c
│   │   ├── rlogind
│   │   ├── start.sh
│   │   ├── telnetd
│   │   ├── users.txt
│   │   └── xinetd.conf
│   │
│   └── step6/
│       │
│       ├── client/
│       │   ├── client.c
│       │   └── Dockerfile
│       │
│       └── server/
│           ├── Dockerfile
│           ├── server.c
│           ├── software_update.bin
│           └── start.sh
│
└── README.md

IMPORTANT:

- step4/login.c is currently missing. Create it using the completed Step 3 login implementation as the starting point.
- step6/client requires verify_update.c, which must be created.
- Step 6 requires certificate-generation functionality and appropriate certificate files.
- Step 7 requires software-update signing, packaging and verification.
- Add additional files only when necessary.
- Keep the existing step3, step4, step5 and step6 directories.

---

# 4. Rubric Requirements – Exactly 10 Criteria

Every criterion must be implemented and tested.

## PART 1: Architecting with Security in Mind

### Criterion 1: Perform a Simplified Threat Model – Step 1

Create:

project/threat_model.md

Requirements:

Identify at least three assets.

Use at least these assets:

1. Embedded device.
2. Central server.
3. User credentials.
4. Device configuration.
5. Software update package.

Create a separate STRIDE table for each asset.

Include:

- Spoofing
- Tampering
- Repudiation
- Information Disclosure
- Denial of Service
- Elevation of Privilege

For each asset, include at least four applicable STRIDE categories.

Each applicable category must contain:

- Threat description.
- Corresponding mitigation.

Categories without applicable threats can be marked N/A.

Ensure the threats and mitigations are realistic for an embedded device architecture.

### Criterion 2: Define User Role Matrix – Step 2

Create:

project/user_role_matrix.md

Define at least three user accounts:

1. Device Operator
2. System Administrator
3. Data Viewer

Include at least four functions:

- View collected data.
- Collect device data.
- Change device configuration.
- Update device software.
- Disable devices.

Create a permission matrix showing which role can perform each function.

Follow the principle of least privilege.

Explain why each permission is assigned to the respective role.

---

## PART 2: Handling Sensitive Information

### Criterion 3: Securely Store Passwords – Step 3

Files:

project/starter/step3/

Implement the following:

- login.c
- hash_utils.c
- hash_utils.h
- generate_hashed_users.c
- Dockerfile
- start.sh

Requirements:

1. Remove all hardcoded passwords from login.c.
2. Remove plaintext password authentication.
3. Keep users.txt as a temporary development-only input file.
4. Review and reuse the provided hashing utility functions where appropriate.
5. Generate a unique random salt for each user.
6. Generate salted password hashes.
7. Create hashed_users.txt before starting login.
8. Read the username, salt and stored hash from hashed_users.txt.
9. Hash the entered password using the corresponding salt.
10. Compare the generated hash with the stored hash.
11. Authenticate only when username and password match.

Expected hashed_users.txt structure:

username:salt:hashed_password

Use a consistent and well-documented format.

Security requirements:

- Use a cryptographically secure random generator such as OpenSSL RAND_bytes().
- Avoid rand() for cryptographic salts.
- Handle malformed user records.
- Avoid unchecked strcpy().
- Handle file errors.
- Restrict permissions on credential files.
- Do not print passwords or hashes in logs.
- Use a proper password-hashing design such as Argon2id or another appropriate password KDF if compatible with the project environment. If preserving the supplied SHA-256 utility is necessary for assignment compatibility, clearly document the limitation and do not describe plain SHA-256 as production-grade password storage.

Update Dockerfile to compile both programs.

Update start.sh to generate hashed_users.txt before launching login.

Add tests for:

- Correct username and password.
- Incorrect password.
- Unknown username.
- Multiple users.
- Different salts.
- Malformed credential records.
- Missing credential file.

---

## PART 3: Handling Input

### Criterion 4: Find and Fix Buffer Overflow – Step 4

Files:

project/starter/step4/

Create the missing login.c.

Reuse the secure authentication implementation from Step 3.

Identify the original buffer overflow vulnerability.

Review all fixed-size character arrays and unsafe input functions.

Requirements:

1. Identify unsafe input operations.
2. Provide long input to demonstrate the original vulnerability in a controlled environment.
3. Fix the vulnerability.
4. Increase buffer capacity where appropriate.
5. Use fgets() and bounded input functions.
6. Validate input length.
7. Handle input truncation.
8. Prevent out-of-bounds memory access.
9. Ensure null termination.
10. Ensure the program remains functional.

Do not rely only on increasing buffer sizes. Use correct bounds checking and safe string handling.

Compile with appropriate security flags, including:

- -Wall
- -Wextra
- -Wpedantic
- -fstack-protector-strong
- -D_FORTIFY_SOURCE=2 where supported

Add long-input tests.

Verify that:

- Long usernames do not crash the program.
- Long passwords do not crash the program.
- Long commands do not crash the program.
- Normal login still works.
- Invalid input is handled safely.

### Criterion 5: Implement Login Lockout – Step 4

Update:

- login.c
- generate_hashed_users.c
- hash_utils.c if necessary
- start.sh
- Dockerfile

Expected hashed_users.txt structure:

username:salt:hashed_password:counter

Requirements:

1. Read the failed-attempt counter from hashed_users.txt.
2. Track failed login attempts separately for each user.
3. Increase the counter after each failed attempt.
4. After three failed attempts, lock that user for five seconds.
5. Reject authentication during the lockout period.
6. Allow authentication attempts again after the lock expires.
7. Reset the failed-attempt counter to zero after successful login.
8. Persist the updated counter in hashed_users.txt after every login attempt.
9. Do not reset other users' counters.
10. Handle application restarts correctly where possible.

Persist the lockout timestamp as an additional field if necessary.

Use time-based locking, not simply sleep(5), because the lockout must apply to the individual user.

Implement safe credential-file updates using temporary files and atomic replacement where appropriate.

Handle concurrent updates and file-access failures safely.

Test cases:

- First incorrect attempt: counter = 1.
- Second incorrect attempt: counter = 2.
- Third incorrect attempt: user locked for 5 seconds.
- Attempt during lockout: rejected.
- Attempt after 5 seconds: authentication permitted.
- Successful login: counter resets to zero.
- Different users: counters remain independent.
- Restart during lockout: remaining lockout is respected.

---

## PART 4: Hardening

### Criterion 6: Identify and Disable Legacy Services – Step 5

Files:

project/starter/step5/

Inspect:

- Dockerfile
- ftpd
- rlogind
- telnetd
- xinetd.conf
- login.c
- start.sh

Identify unnecessary legacy services using:

nmap

and/or:

netstat

Services to investigate:

- FTP
- Telnet
- Rlogin

Requirements:

1. Identify running services.
2. Identify their listening ports.
3. Disable unnecessary services through their configuration files.
4. Remove unnecessary service packages from the Dockerfile.
5. Remove independent service startup commands.
6. Verify that disabled services are not accessible.
7. Ensure only required application services remain active.

Do not simply change configuration files without verifying their actual running status.

Produce:

project/step5_hardening_report.md

Include:

- Initial service scan.
- Identified legacy services.
- Configuration changes.
- Dockerfile changes.
- Final service scan.
- Verification results.

### Criterion 7: Find and Remove Unnecessary Code – Step 5

Inspect step5/login.c.

Identify:

- Debug-only functions.
- Unused functions.
- Dead code.
- Unnecessary variables.
- Unreachable statements.
- Hardcoded credentials.
- Non-production functionality.

Remove unnecessary code without breaking the required application functionality.

Preserve necessary application behavior.

Compile and test after changes.

Verify:

- Successful compilation.
- Correct login functionality.
- No unnecessary services.
- No unused or unreachable code remaining in the relevant application.

---

## PART 5: Secure Communication and Updates

### Criterion 8: Establish Secure Communication – Step 6

Existing directories:

project/starter/step6/client/

project/starter/step6/server/

Implement mutual TLS communication using OpenSSL.

Create or update:

client/client.c

client/Dockerfile

server/server.c

server/Dockerfile

server/start.sh

Also create a suitable certificate-generation script.

Certificate requirements:

Generate:

1. Root CA private key.
2. Root CA certificate.
3. Server private key.
4. Server certificate signed by the root CA.
5. Client private key.
6. Client certificate signed by the root CA.

Use appropriate certificate extensions and separate client/server certificate purposes.

The root CA private key must not be copied into client or server containers.

Server requirements:

- Listen on port 8443.
- Load server certificate.
- Load server private key.
- Load trusted root CA certificate.
- Require a valid client certificate.
- Support TLS 1.3.
- Verify client certificates.
- Send the software update to authenticated clients.

Client requirements:

- Connect to the server using Docker networking.
- Load client certificate.
- Load client private key.
- Load trusted root CA certificate.
- Verify server certificate.
- Verify server hostname.
- Require TLS 1.3.
- Receive the software update.
- Save the received file as received_update.bin or the agreed update-package filename.

Implement correct error handling and resource cleanup.

Do not disable certificate verification.

Do not accept invalid certificates.

Handle partial SSL reads and writes correctly.

### Docker networking

Use a shared Docker network.

The existing hostname:

server

can be used for the server container.

Document exact build and run commands.

### output.txt requirement

Create:

project/output.txt

It must contain:

1. Complete output from:

openssl s_client -connect server:8443 -servername server -CAfile rootCA.crt -cert client.crt -key client.key

Execute this inside the client container.

The output must demonstrate:

- Server certificate information.
- Successful certificate verification.
- TLS handshake.
- TLS 1.3 negotiated.
- Successful communication.
- Actual received software-update data or package evidence.

2. Output from:

cat received_update.bin | strings

Also execute this inside the client container.

Capture genuine command output.

Do not fabricate output or claim successful TLS negotiation without actually running the test.

If the update is transferred as a ZIP package, capture the corresponding actual binary contents after extraction.

---

### Criterion 9: Perform a Secure Software Update – Step 7

Create a secure software-update archive.

Required archive contents:

software_update.zip

- software_update.bin
- software_update.sig
- checksum.txt
- software_update.crt

Requirements:

1. Use the existing software_update.bin as the initial software binary.
2. Generate a dedicated software-update private key.
3. Generate a software-update certificate signed by the root CA.
4. Generate SHA-256 checksum of the software binary.
5. Digitally sign the software binary using the software-update private key.
6. Create the ZIP archive.
7. Store the archive on the server.
8. Configure the server to transfer the archive securely using TLS.

Use OpenSSL for signing.

For example:

openssl dgst -sha256 -sign software_update.key -out software_update.sig software_update.bin

Generate the checksum using:

sha256sum software_update.bin

Do not distribute the software-update private key to the client.

Ensure the client receives the binary, signature, checksum and certificate.

Document how to regenerate the archive when the software binary changes.

---

### Criterion 10: Implement Software Update Verification – Step 7

Create:

project/starter/step6/client/verify_update.c

Implement actual C verification using OpenSSL.

The verification process must include:

**A. Certificate verification**

- Load rootCA.crt.
- Load software_update.crt.
- Verify the software-update certificate against the root CA.
- Reject an untrusted or invalid certificate.
- Check validity dates and appropriate certificate purpose.

**B. Digital signature verification**

- Extract the public key from software_update.crt.
- Load software_update.sig.
- Load software_update.bin.
- Verify the signature using OpenSSL EVP APIs.
- Reject modified or invalid signatures.

**C. Checksum verification**

- Calculate the SHA-256 checksum of the received software binary.
- Read the expected checksum from checksum.txt.
- Compare both values.
- Reject any mismatch.

**D. Update acceptance**

Accept the update only when:

- Certificate verification succeeds.
- Digital signature verification succeeds.
- Checksum verification succeeds.

Otherwise:

- Reject the update.
- Do not execute or install the binary.
- Display a meaningful error.
- Return a non-zero exit code.

Handle missing files, corrupted archives, invalid certificates and malformed signatures.

Add automated tests for:

- Valid update.
- Modified software binary.
- Invalid signature.
- Invalid software-update certificate.
- Untrusted root CA.
- Incorrect checksum.
- Missing signature.
- Missing checksum.
- Missing certificate.

Ensure the verification code is compiled and executed in the client environment.

---

# 5. Testing and Quality Assurance

Create an automated test suite covering the 10 rubric criteria.

Suggested structure:

project/
│
├── tests/
│   ├── test_password_security.sh
│   ├── test_buffer_overflow.sh
│   ├── test_login_lockout.sh
│   ├── test_service_hardening.sh
│   ├── test_tls.sh
│   └── test_software_update.sh
│
└── test_results.md

Tests should verify actual application behavior rather than only checking whether files exist.

For each test, record:

- Test ID.
- Test objective.
- Execution command.
- Expected result.
- Actual result.
- PASS/FAIL status.

Do not fabricate test results.

Where a test cannot execute because of an unavailable dependency or environment limitation, document the exact reason and provide the command needed to run it.

Use temporary test directories and disposable containers so tests do not overwrite original credentials or certificates unexpectedly.

---

# 6. README Documentation

Update the main project README.md.

It must include:

1. Project overview.
2. Architecture explanation.
3. Technology stack.
4. Project structure.
5. Prerequisites.
6. Docker installation requirements.
7. Build instructions.
8. Step 1 threat modelling explanation.
9. Step 2 role matrix explanation.
10. Step 3 password security implementation.
11. Step 4 overflow and lockout implementation.
12. Step 5 hardening implementation.
13. Step 6 TLS communication implementation.
14. Step 7 secure update implementation.
15. Testing instructions.
16. Expected outputs.
17. Security considerations.
18. Known limitations.

Include exact terminal commands for running each stage.

Add links to the relevant source files and documentation.

Keep explanations clear enough for a Udacity reviewer to understand the implementation without having to reverse-engineer the code.

---

# 7. Implementation Workflow

Follow this execution sequence.

PHASE 1 – Project Inspection

- Inspect all existing files.
- Identify missing implementations.
- Identify security vulnerabilities.
- Map existing code to all 10 rubrics.
- Create an implementation plan.

PHASE 2 – Documentation

- Create threat_model.md.
- Create user_role_matrix.md.

PHASE 3 – Password Security

- Implement Step 3.
- Compile.
- Test authentication.
- Validate hashed_users.txt.

PHASE 4 – Input Security

- Create Step 4 login.c.
- Fix buffer overflow.
- Implement persistent lockout.
- Compile and test.

PHASE 5 – Hardening

- Fix Step 5 Dockerfile.
- Disable unnecessary services.
- Remove unnecessary code.
- Run network scans.
- Create hardening report.

PHASE 6 – TLS

- Generate certificates.
- Implement server TLS.
- Implement client TLS.
- Configure Docker networking.
- Test TLS 1.3.
- Generate actual output.txt.

PHASE 7 – Secure Updates

- Generate software-update certificate.
- Generate checksum.
- Generate signature.
- Create ZIP archive.
- Implement verify_update.c.
- Test valid and invalid update packages.

PHASE 8 – Final Validation

- Build all Docker images.
- Run all available tests.
- Fix compilation errors.
- Fix runtime errors.
- Verify all 10 rubric criteria.
- Update README.md.
- Generate test_results.md.

Do not skip phases.

Do not stop after completing one phase. Continue until all feasible implementation and testing work is completed.

---

# 8. Coding Standards

Follow these standards:

- Use modular and readable C code.
- Add meaningful comments.
- Use appropriate error handling.
- Avoid memory leaks.
- Avoid buffer overflows.
- Avoid hardcoded secrets.
- Avoid insecure cryptographic practices.
- Use OpenSSL EVP APIs for cryptographic operations.
- Use appropriate file permissions.
- Use Docker for reproducible environments.
- Use meaningful function names.
- Compile with warnings enabled.
- Avoid unnecessary external dependencies.
- Ensure compatibility between the client and server.
- Do not commit private keys or production credentials.

Do not introduce unnecessary frameworks or convert the project into a different programming language.

The main implementation must remain in C, shell scripts, Docker and Markdown.

# 9. Final Rubric Compliance Report

Create:

project/rubric_compliance_report.md

Use this exact table structure:

| Rubric No. | Criterion | Implementation Files | Test Evidence | Status |
|---|---|---|---|---|
| 1 | STRIDE threat model | threat_model.md | Document review | PASS/FAIL |
| 2 | User role matrix | user_role_matrix.md | Document review | PASS/FAIL |
| 3 | Secure password storage | Step 3 files | Authentication tests | PASS/FAIL |
| 4 | Buffer overflow protection | Step 4 login.c | Long-input tests | PASS/FAIL |
| 5 | Login lockout | Step 4 files | Lockout tests | PASS/FAIL |
| 6 | Disable legacy services | Step 5 files | Nmap/netstat results | PASS/FAIL |
| 7 | Remove unnecessary code | Step 5 login.c | Compilation and code review | PASS/FAIL |
| 8 | Secure TLS communication | Step 6 files | output.txt | PASS/FAIL |
| 9 | Secure software update | Update archive files | Archive inspection | PASS/FAIL |
| 10 | Software update verification | verify_update.c | Positive and negative tests | PASS/FAIL |

Only mark PASS when the actual implementation and required evidence satisfy the rubric.

If any requirement is incomplete, mark it FAIL and explain precisely what remains.

# 10. Final Acceptance Criteria

The project is complete only when:

1. All 10 rubric criteria are implemented.
2. All required source files exist.
3. All C programs compile successfully.
4. Docker images build successfully.
5. Step 3 authentication works with salted hashes.
6. Step 4 protects against buffer overflow.
7. Step 4 implements the required three-attempt, five-second lockout.
8. Step 5 disables unnecessary legacy services.
9. Step 6 successfully establishes mutual TLS 1.3 communication.
10. output.txt contains genuine required command output.
11. Step 7 generates the signed software-update archive.
12. verify_update.c successfully verifies authentic packages.
13. Tampered or invalid updates are rejected.
14. Automated tests execute and their actual results are documented.
15. README.md explains the entire project.
16. rubric_compliance_report.md documents all 10 criteria.

## Final Instruction

Work directly inside the existing project workspace.

First inspect the entire codebase and prepare a concise implementation plan. Then execute the plan, editing and creating the necessary files.

Do not ask me to manually implement code that you can implement yourself.

Do not merely provide suggestions or sample code. Make the actual changes, compile the programs, run the tests and fix discovered issues.

If Docker, OpenSSL or another required tool is unavailable, continue with all other feasible work and clearly document the blocked execution steps.

At the end, provide a concise completion report containing:

- Files created.
- Files modified.
- Features implemented.
- Docker build results.
- Compilation results.
- Automated test results.
- Rubric compliance: PASS/FAIL for all 10 criteria.
- Remaining issues, if any.
- Exact commands to run the completed project.

**Priority: Correctness, security, actual functionality and complete Udacity rubric compliance over speed.**