# **Project Rubric – Securing an Embedded System**

**Total Rubric Criteria: 10**

## **Part 1: Architecting with Security in Mind**

| **No.** | **Criteria**                               | **Submission Requirements**                                                                                                                                                                                                                                                                            
| 1       | Perform a simplified threat model (Step 1) | Identify at least three assets. Create a STRIDE table for each asset, identifying one threat and corresponding mitigation for each applicable STRIDE category. At least 4 of the 6 STRIDE categories must be included per asset. Categories without applicable threats or mitigations can be marked as N/A. |
| 2       | Define user role matrix (Step 2)           | Create a user role matrix containing at least 3 different accounts (users) and 4 different functions. Assign appropriate permissions to each account based on the architecture diagram and the principle of least privilege.                                                                                |

## **Part 2: Handling Sensitive Information**

| **No.** | **Criteria**                                                 | **Submission Requirements**                                                                                                                                                                                                                                                                                                                                                                                                                                                                    
| 3       | Securely code sensitive information into the system (Step 3) | Review the code and remove all plaintext and hardcoded passwords from the login implementation. Store the initial plaintext credentials temporarily in `users.txt` for development purposes. Review the provided `hash_utils.c`, `hash_utils.h`, and `generate_hashed_users.c` files. Compile and execute `generate_hashed_users.c` through the Dockerfile or `start.sh` to generate `hashed_users.txt` containing salted and hashed passwords before login starts. Update `login.c` to read the stored salt and hashed password, hash the entered password using the corresponding salt, compare the hashes, and authenticate users only when the credentials match. |

## **Part 3: Handling Input**

| **No.** | **Criteria**                                          | **Submission Requirements**                                                                                                                                                                             
| 4       | Find and fix a buffer overflow vulnerability (Step 4) | Review the code and identify the buffer overflow vulnerability. Provide a long input to demonstrate the vulnerability. Fix it by increasing the buffer size and replacing unsafe input functions with appropriate safe alternatives. Verify that long input does not cause a buffer overflow, crash or unexpected behaviour, and confirm that the program remains functional. |
| 5       | Add a lockout threshold (Step 4)                      | Update `login.c` to read the failed-attempt counter from `hashed_users.txt`. Implement a 5-second timer lock after 3 failed login attempts for the same user. Reset the failed-attempt counter to 0 after successful authentication. Update `hashed_users.txt` after every login attempt to persist the counter value.                                                        |

## **Part 4: Hardening**

| **No.** | **Criteria**                                  | **Submission Requirements**                                                                                                                                                                            
| 6       | Identify and disable legacy services (Step 5) | Identify running legacy services using `nmap` or `netstat`. Disable all unnecessary legacy services by modifying the appropriate service configurations. Verify that the services are no longer running or accessible.                     |
| 7       | Find and remove unnecessary code (Step 5)     | Review the source code and identify non-production, dead or unused code. Remove unnecessary code without affecting required functionality. Verify that the application continues to compile and operate correctly after the modifications. |

## **Part 5: Secure Communication and Updates**

| **No.** | **Criteria**                                    | **Submission Requirements**                                                                                                                                                                                                                                                                                                                                                                                                                                                                   
| 8       | Establish secure communication (Step 6)         | Generate a root CA certificate and private keys for both server and client. Generate server and client certificates signed using the root CA private key. Establish secure communication using TLS 1.3. Submit a file named `output.txt` containing: **(1)** the complete output from the `openssl s_client -connect` command executed inside the client container, demonstrating the server certificate, TLS handshake, TLS 1.3 usage and received software update binary; **(2)** the output from `cat received_update.bin \\| strings`, also executed inside the client container. |
| 9       | Perform a secure software update (Step 7)       | Create a software update ZIP archive containing the software update binary, generated digital signature, checksum of the software binary and the `software_update` certificate. Store the archive on the server.                                                                                                                                                                                                                                                                                                                                                                      |
| 10      | Implement software update verification (Step 7) | Create `verify_update.c` on the client. Implement verification of the software-update certificate using the root CA certificate, verification of the software update's digital signature using the public key from the software-update certificate, and verification of the software binary's checksum after it has been received by the client. Reject the update if any verification fails.                                                                                                                                                                                         |

**Final rubric summary**

10 criteria

| Project section                    | Criteria |
| ---------------------------------- | -------- |
| Architecting with Security in Mind | 2        |
| Handling Sensitive Information     | 1        |
| Handling Input                     | 2        |
| Hardening                          | 2        |
| Secure Communication and Updates   | 3        |
| **Total**                          | **10**   |