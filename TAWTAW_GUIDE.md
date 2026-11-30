# TawTaw Chat Technical and Presentation Guide

TawTaw is a C terminal application that sends text messages between user accounts. Each running copy keeps its own accounts and mailboxes in local files. Two copies can deliver messages over IPv4, including one on a Windows host and one in a Linux virtual machine on that same PC. This guide follows the code from startup through account verification, message transport, and inbox storage. It also includes a live demonstration and questions to practice for an oral presentation.

## A short opening for the presentation

> TawTaw is a messaging application written in C. Every instance can send messages and also listens for incoming messages in the background. It can look for a recipient on the local network using UDP, then deliver the message using TCP. The receiving app checks the destination account, saves the message to its mailbox, and replies with a delivery status. Windows and Linux use their own socket and threading APIs with the same message format, so a Windows host and a Linux virtual machine can exchange messages.

## Live demonstration on Windows and Linux

### Build both copies

Use the same project revision on both operating systems. Copy or clone the project into the Linux VM. A VMware shared folder can transfer the source, but use a separate writable working directory for the app on each side. Relative filenames in the C code resolve against the working directory of the running process.

On Windows, open PowerShell in the project folder with MinGW-w64 GCC available.

```powershell
gcc -std=c11 -Wall -Wextra Tawtaw.c Message.c Level2.c account.c Affichage.c Network.c -o TawTaw.exe -lws2_32
$demoExe = Join-Path (Get-Location) 'TawTaw.exe'
$demoDir = Join-Path $env:TEMP 'tawtaw-demo-windows'
New-Item -ItemType Directory -Path $demoDir -Force | Out-Null
Set-Location $demoDir
& $demoExe
```

On Linux, open a terminal in the VM in its copy of the project folder. On Debian or Ubuntu, `sudo apt install build-essential` supplies GCC if needed.

```bash
gcc -std=c11 -Wall -Wextra -pthread Tawtaw.c Message.c Level2.c account.c Affichage.c Network.c -o tawtaw
demo_exe="$PWD/tawtaw"
mkdir -p "$HOME/tawtaw-demo-linux"
cd "$HOME/tawtaw-demo-linux"
"$demo_exe"
```

A fresh directory starts with an empty account list. If you repeat the demo with the same directories, use the accounts already created there or choose new empty directories. The repository's Windows executable can be rebuilt with the command above so it matches the source you present.

### Connect the Windows host and Linux guest

1. In **VMware Workstation**, open the Linux VM's settings and set a connected network adapter to **Host-only**, using **VMnet1** for the default host-only network. In **VirtualBox**, select **Host-only Adapter** and choose the host-only network from the list. If you need the VM's existing NAT adapter for internet access, you can keep it and add a second adapter for host-only traffic. [VMware network modes](https://knowledge.broadcom.com/external/article?legacyId=1006480) · [VirtualBox virtual networking](https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/networkingdetails.html)
2. In a second Windows terminal run `ipconfig` and find the IPv4 address of the host-only adapter, such as **VMware Network Adapter VMnet1**. In a second Linux terminal run `ip -4 -br address` and find the guest address on that same subnet. If the guest has several interfaces, check which address belongs to the host-only adapter.
3. Keep TawTaw open on both sides. If a firewall blocks connections, allow incoming **TCP 5050** from the other side's host-only address. Allow **UDP 5050** only if you plan to demonstrate automatic discovery. The direct-address demo uses TCP alone.

These addresses illustrate a host-only network with a `/24` subnet. Substitute the addresses your machine shows.

| Side | Example IPv4 | Demo username | Address entered on the other side |
| --- | --- | --- | --- |
| Windows host | `192.168.56.1` | `winuser` | `winuser@192.168.56.1` |
| Linux VM | `192.168.56.101` | `linuser` | `linuser@192.168.56.101` |

The host and guest have separate operating systems and separate network stacks. Both can listen on port 5050 because each has its own IPv4 address. The loopback address `127.0.0.1` addresses the operating system where you type it. It is useful for a same-OS test.

### Deliver a message in each direction

1. In each instance choose **2 → Create an account**. Use `winuser` on Windows and `linuser` on Linux. A sample demo password is `DemoPass7!`. Use separate demo accounts from your personal accounts.
2. Log in on Windows with **1 → Log in**. Choose **3 → Send a message**, enter `linuser@<Linux-IPv4>` using the actual address without angle brackets, and enter a subject such as `HostDemo` and a message such as `Hello from Windows`.
3. On Linux, log in if needed and choose **4 → Check your Messages → 4 → View my INBOX**. Show the received message. On Windows, **4 → Check your Messages → 5 → View my OUTBOX** shows the sender's saved copy.
4. Reply from Linux using `winuser@<Windows-IPv4>`, subject `GuestDemo`, and message `Hello from Linux`. Open the Windows inbox again.
5. To demonstrate background receiving, log out on one side while leaving the app at its welcome menu. Send another message to that account, then log in and view the inbox. The receiver can save messages whenever TawTaw is running.

Each send contacts the remote app immediately. The sender gets a status after the receiver attempts the write. The receiving terminal displays the updated mailbox when you open its inbox. An inbox already printed in the terminal is a snapshot.

### Diagnose a failed demo

| Observation | What to check |
| --- | --- |
| Either side has no address on the host-only network | Check that the virtual cable is connected, both interfaces are on the same virtual network, and the guest obtained an IPv4 address. |
| The sender cannot reach TawTaw | Check the recipient IPv4, listener startup, inbound TCP port 5050, and the route on the host-only adapter. |
| TawTaw reports that the recipient account does not exist on that PC | TCP reached a TawTaw instance. Check spelling, case, and the receiver's working directory and `Account.txt`. |
| TawTaw reports that the mailbox is busy | Finish the other side's mailbox or account edit, then retry. Some menu operations hold the lock while reading user input. |
| Automatic discovery finds no account but direct sending works | The IPv4 path for TCP works. Check UDP 5050, the broadcast route, firewall rules, and whether a local account matched first. |
| The app reports it cannot listen on port 5050 | Check for another instance or service listening in that same operating system. An instance whose bind failed can still use the local mailbox and may still send outbound. |
| Login works but the inbox is empty | Check which account is logged in, which inbox or outbox filter is selected, and whether you opened the menu again after sending. |

For a connection check, substitute the guest address in `Test-NetConnection 192.168.56.101 -Port 5050` from Windows. On Linux, `ss -ltnp 'sport = :5050'` shows a local TCP listener, and `nc -vz 192.168.56.1 5050` checks the path to Windows if Netcat is available. These checks confirm TCP reachability. For a full delivery test, send through TawTaw.

If Windows Firewall is the blocker, this example allows only TCP delivery from the example Linux address on the named host-only interface. Run it from an elevated PowerShell after substituting both values. [Microsoft New-NetFirewallRule documentation](https://learn.microsoft.com/en-us/powershell/module/netsecurity/new-netfirewallrule?view=windowsdefender)

```powershell
New-NetFirewallRule -DisplayName 'TawTaw VM TCP 5050' -Direction Inbound -Action Allow -Protocol TCP -LocalPort 5050 -RemoteAddress 192.168.56.101 -InterfaceAlias 'VMware Network Adapter VMnet1'
```

### Verification before the presentation

The Windows and Linux builds compiled with `-Wall -Wextra -Werror`. Using a Windows process and a native Linux process in Docker, delivery succeeded in both directions through the application's send menu. The test also checked a 499-byte message, rejection of an unknown account, the sender's outbox, reception while the Windows app was at the welcome menu, and Linux login using a Windows-written CRLF account file. A separate Linux-to-Linux test verified UDP discovery followed by TCP delivery.

The live demo also checks the VMware or VirtualBox network on the presentation machine. Run the two-direction test above once with that specific VM and record the addresses that worked.

## Source files and responsibilities

| Source | Responsibility | Where to begin reading |
| --- | --- | --- |
| [Tawtaw.c](Tawtaw.c) | Starts the program and dispatches the welcome and account menus. | `main` |
| [Affichage.c](Affichage.c) and [Affichage.h](Affichage.h) | Draw banners, menus, page headings, separators, and ANSI colors. | `MENU_BIENVENUE`, `MENU_PRINCIPAL`, `MENU_VIEW_BOX` |
| [account.c](account.c) and [account.h](account.h) | Define the `compte` type and handle registration, login, modification, and deletion. | `Connection`, `create_account`, `gestion_fichier`, `modification`, `Supprimer_compte` |
| [Level2.c](Level2.c) and [Level2.h](Level2.h) | Read account input, validate names and passwords, build mailbox filenames, and calculate the password hash. | `saisir_account`, `secure_login`, `secure_mot_de_passe`, `hash`, `existe_login` |
| [Message.c](Message.c) and [Message.h](Message.h) | Define the `lettre` type and the mailbox record format. Send, timestamp, append, display, filter, and delete messages. | `sendMessage`, `stamp_message`, `append_message`, `viewbox`, `deleteMessage` |
| [Network.c](Network.c) and [Network.h](Network.h) | Set up background workers, implement UDP discovery and TCP delivery, and coordinate access to files. | `start_network`, `discover_recipient`, `deliver_message`, `receive_message` |

The `.h` files declare types, constants, and functions other source files use. Each `.c` file provides its own function definitions. GCC compiles the six source files and links their definitions into one executable. The spelling of `Level2.h` in an `#include` must match the filename on a case-sensitive Linux filesystem.

### Startup and menu control

In `Tawtaw.c`, `main` opens `Account.txt` in append mode to create it if needed while preserving existing data. It starts the network before displaying the welcome menu. This order lets the listener deliver to existing accounts even while nobody is logged in.

The welcome menu dispatches login, registration, credits, and program exit. A successful `Connection` sets the account's mailbox filename from its login and leads to the account menu. The account menu can modify or delete the account, send, view, and delete messages, or log out. Login state belongs to the terminal's menu logic. The networking workers find accounts in the local registry.

```text
main
  ├── open or create Account.txt
  ├── start_network
  │     ├── TCP listener thread
  │     └── UDP discovery thread
  └── welcome menu
        ├── create account
        ├── log in → account menu → send, view, modify, delete, or log out
        ├── credits
        └── quit
```

## Account data and operations

### The account structure and disk layout

The account structure in `account.h` holds a login, the password entered in the terminal, and a mailbox filename.

```c
#define MAX_LENGTH_ACC 40

typedef struct compte {
    char login[MAX_LENGTH_ACC];
    char mot_de_passe[MAX_LENGTH_ACC];
    char Filename[MAX_LENGTH_ACC + 4];
} compte;
```

A 40-byte array fits up to 39 bytes of text and the terminating NUL byte. `Filename` gives room to add `.txt` to the login and keep the terminator. The account structure exists in memory. `Account.txt` stores one `login:decimal_hash` row per registered account, and each account's `<login>.txt` file holds its messages.

`create_Filename` copies the login and appends `.txt`. `existe_login` scans the account file with `fgets`. For each row with a colon, it puts a NUL at that colon to isolate the login and checks exact equality with `strcmp`.

### Input rules and registration

`saisir_account` uses a mode argument. Mode `1` reads the login, mode `2` reads the password, and the caller uses mode `3` when it needs both. It strips the line ending after reading.

`secure_login` requires a login of at least four characters with letters or digits only. It returns `0` for a valid name, `1` for a short name, `2` for disallowed characters, and `3` if it finds a space after the length check. The subject field reuses this function. Registration checks uniqueness in the local account file and checks it again under the file lock immediately before creating the account.

`secure_mot_de_passe` scans the entered password to count uppercase letters, lowercase letters, digits, and nonalphanumeric characters. A valid password has at least eight characters, has each of those four kinds, and contains no literal spaces. The function returns `0` when all checks pass. The UI uses codes `1` through `6` for space, missing special character, missing uppercase, missing lowercase, missing digit, and minimum length.

`gestion_fichier` creates the empty mailbox and calls `add_line` to append the credential record. For the demo, choose ordinary alphanumeric usernames such as `winuser` and `linuser`. Usernames such as `Account` and `temp` can collide with files the application uses internally.

### Password hashing and login

The password hash is the multiply-by-33 variant of DJB2. It starts at 5381 and processes each nonzero password byte. An unsigned 32-bit value wraps modulo `2^32`. The signed-byte interpretation preserves the original Windows behavior for bytes above the ASCII range.

```c
uint32_t hash(const compte *Tawtaw) {
    uint32_t value = 5381;
    const signed char *password = (const signed char *)Tawtaw->mot_de_passe;
    while (*password)
        value = value * UINT32_C(33) + (uint32_t)*password++;
    return value;
}
```

As a small arithmetic example, one ASCII `A` transforms 5381 to `5381 × 33 + 65 = 177638`. The calculation continues for every password byte. One character alone would fail the registration rule.

Using `uint32_t` keeps the result the same on Windows and Linux. With the original `unsigned long`, 64-bit Windows and typical 64-bit Linux builds use different widths. `PRIu32` formats the fixed-width result as decimal on both systems. `Connection` strips line endings from the stored hash so it can read account records written with Windows CRLF or Linux LF.

At login, `Connection` reads the entered login and password, calculates the decimal hash once, acquires the mailbox lock, and scans for the exact login and hash pair. It releases the lock before returning. A logged-in account's entered password is also kept in memory for `verify_password`. That function uses a separate stack-allocated `compte` for up to three password attempts before account modification or deletion. Three failures return to the welcome menu.

This hash is fast, unsalted, and unsuitable for real credential storage. Different passwords can produce the same 32-bit value. A dedicated password hashing algorithm such as Argon2id with a unique salt would improve credential storage. The demonstration uses disposable passwords.

### Editing and deleting an account

- `modification` handles login, password, or both. The program asks for the existing password before showing the modification menu.
- A login change validates the new login, derives a new filename, and uses `modify_messages` to write records to the new mailbox. The function updates matching source or destination names in the mailbox it rewrites. Independent copies stored on other machines retain the names they had when delivered.
- A password change validates the new password and checks that it differs from the current one. After a change, the account code removes the old account row, appends the new row, and updates the in-memory account.
- `supprimer_account` copies every other registry row into `temp.txt`, comparing the exact field before the colon. `Supprimer_compte` then removes the user's mailbox. Deleting an account affects this instance's storage.

## Message data and mailbox logic

### In-memory fields

`lettre` contains the source and destination usernames, subject, content, month, day, hour, minute, and a mailbox record number named `nmbre`. The name and subject buffers each hold 40 bytes. The content buffer holds 500 bytes. The largest valid text fields are 39, 39, 39, and 499 bytes respectively, plus their four terminators. The timestamp and record number are local storage fields.

`stamp_message` reads the machine's clock and converts it to local calendar time. Linux uses `localtime_r` and Windows uses `localtime_s` so the menu and listener can each supply their own `struct tm`. The C calendar reports months from zero through eleven, so the program adds one. The timestamp stores month, day, hour, and minute. A recipient and sender can see different times because each side sets its own timestamp for its stored copy.

### Mailbox record format

`append_message` counts existing lines through `count_message`, assigns the next record number, formats the message, and closes the output stream. The close result matters because writes buffered by the C library can fail when the stream flushes. A new or empty mailbox starts at record number `1`.

```text
(winuser:linuser:HostDemo:Hello from Windows:11,30,14,05:1)
```

This record contains source `winuser`, destination `linuser`, subject `HostDemo`, body `Hello from Windows`, month `11`, day `30`, time `14:05`, and record number `1`. The colon separates fields. `MESSAGE_FORMAT_OUT` is the `fprintf` format for writing, and `MESSAGE_FORMAT_IN` is the bounded `fscanf` format for reading. The latter expects nine assignments. The field widths leave space in the arrays for a terminating NUL.

The sender's input code uses `prompt_message_field` to read each field. If a line is too long, the function drains the remainder before returning an error. The subject must satisfy the alphanumeric rule. Content must be nonempty and exclude colons, carriage returns, and tabs. The TCP receiver also rejects ASCII control bytes and the delete control byte, so its incoming validation is stricter than the local text check. The code uses bytes for storage and lengths.

### Local and network sending

`sendMessage` reads the destination first and splits an explicit `username@IPv4` at the `@`.

1. With an explicit IPv4 address, it contacts that address over TCP.
2. With a bare username found in local `Account.txt`, it appends the message directly to the recipient's local mailbox.
3. With a bare username absent from local `Account.txt`, it uses UDP discovery to get an address, then contacts that address over TCP.
4. Once remote delivery is acknowledged or the local recipient's write succeeds, it appends a sender copy to the sender's own mailbox. A message addressed to the sender's own local account uses one record for both roles.

The local recipient check runs again under the lock immediately before the write. A remote send waits for the receiver's status before appending the sender copy. This keeps the lock free while waiting on network I/O. If only the sender's copy fails, the UI reports successful delivery and a separate outbox error.

This excerpt shows the destination decision inside `sendMessage`. `ip` initially points to the text after an explicit `@` or is null. A discovered address fills the same variable and follows the same TCP delivery path.

```c
char discovered_ip[16];
if (!ip && !existe_login(address)) {
    puts("Looking for the recipient on the local network...");
    fflush(stdout);
    if (!discover_recipient(address, discovered_ip))
        return;
    ip = discovered_ip;
}
strcpy(message.destinataire, address);
```

### Viewing and deleting records

`viewbox` scans the current user's message file and calls `AFFICHE_MESSAGE` for records matching the menu selection. There is one physical mailbox file for each account. The inbox filter matches `destinataire` against the logged-in name. The outbox filter matches `source`. Other filters show all records, matches by subject, records involving another user in either role, and records with a matching month and day.

`deleteMessage` opens an input mailbox and a temporary output file. It writes the records that survive the selected filter, giving them consecutive local numbers, then replaces the old mailbox. The deletion options are all records, by subject, by username, by number, inbox, outbox, and day. Deleting your own copy leaves the other account's saved copy available. The initial line-counting and filtering approach uses linear scans. In particular, append scans the mailbox once to determine the next record number.

## Networking and the application protocol

### Every instance has two roles

`start_network` binds a TCP listening socket to IPv4 `0.0.0.0:5050` and starts `listen_for_messages`. It also starts a separate UDP socket on port 5050 for `listen_for_discovery`. The wildcard address lets the socket receive on available IPv4 interfaces, subject to firewall rules. TCP and UDP have separate port spaces, so both can use the number 5050.

A send creates a client socket with `connect`. The other instance accepts that connection as a server. Later the roles can reverse. There is no central relay or shared mailbox server. The TCP listener handles one accepted client at a time, while the UDP worker and main menu run separately. The app closes a TCP connection after sending one message and receiving its status. [TCP specification, RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.html)

### UDP username discovery

`discover_recipient` enables `SO_BROADCAST`, sends the bare username to `255.255.255.255:5050`, and watches the socket with `select` for up to about 1.2 seconds. The discovery payload is the username bytes without a terminating NUL on the wire.

Each listening instance checks the name and takes a nonblocking mailbox lock. If the account exists, it echoes the username back to the querying socket. The client checks the returned bytes, length, and UDP source port, then records the sender's IPv4 address. A second reply for the same username from a different address makes the result ambiguous. The app then asks for `username@IPv4`. Browsing a network with several adapters can depend on which interface the OS chooses for the broadcast.

UDP provides a lightweight query and reply. A broadcast can be blocked, lost, or restricted to one network segment. The recipient echo advertises the account's presence. The TCP delivery step still checks that the destination account exists when it receives the message.

### TCP message framing

TCP provides an ordered byte stream. The receiving side can get fewer bytes than requested in one `recv`, even when the sender passed the full message to one `send`. TawTaw's `transfer` loop advances its buffer pointer after each successful call and continues until the requested number of bytes have been transferred. [TCP byte stream and segmentation, RFC 9293](https://www.rfc-editor.org/rfc/rfc9293.html#section-3.7)

Each message uses this layout.

| Part | Bytes | Purpose |
| --- | --- | --- |
| Length header | 2 | Unsigned 16-bit payload length in network byte order. `htons` converts it when sending, and `ntohs` converts it when receiving. |
| Payload | At most 620 | Source, destination, subject, and content. Each field ends with one NUL byte, including the final content field. |
| Reply | 1 | A status character sent back by the receiver after it processes the payload. |

For example, `winuser\0linuser\0Host1\0Hello VM\0` uses `7 + 7 + 5 + 8 + 4 = 31` bytes. The two header bytes are `00 1F` in hexadecimal. `\0` here represents a single byte of value zero. The timestamp and record number are added locally to each saved copy.

`deliver_message` checks the IPv4 string with `inet_pton`. It builds the payload with `snprintf` and explicit NUL separators, sends the header and payload with `transfer`, and reads the one-byte reply. The receiver gets the length first, rejects zero or excessive lengths, reads the declared payload, and calls `copy_field` four times. The parser requires a terminator and a nonempty value for each field, enforces each field's capacity and character restrictions, and rejects extra bytes after the final field. It then validates the two usernames and subject.

This excerpt shows the start of `receive_message`. The first `transfer` fills the fixed-length header. The second reads the payload only after the length check succeeds. In these calls, the final argument `0` tells `transfer` to receive bytes.

```c
uint16_t header;
char payload[PAYLOAD_CAPACITY];
if (!transfer(peer, (char *)&header, sizeof(header), 0))
    return 'I';

int length = ntohs(header);
if (length == 0 || (size_t)length > sizeof(payload) ||
    !transfer(peer, payload, length, 0))
    return 'I';
```

### Receiver status and the meaning of success

`receive_message` waits up to roughly one second to access the local files. It checks the destination against the account registry, timestamps the message, and attempts to append to that user's mailbox. It releases the lock and returns a status to the listener, which writes one byte back across the TCP connection.

| Code | Meaning |
| --- | --- |
| `Y` | The destination exists and its mailbox append and stream close succeeded. |
| `U` | No matching account exists in the receiving instance's account file. |
| `B` | The receiver could not acquire the mailbox lock. |
| `I` | The receiver could not read a complete frame or rejected its length, fields, or format. |
| `E` | The destination account exists but saving to its mailbox failed. |

TCP delivery and application delivery mean different things. TCP transports bytes, while TawTaw's `Y` tells the sender that the app saved the record. It is a write acknowledgment. Reading the message is a separate action. If the receiver writes the message but the connection drops before the sender gets `Y`, the sender cannot know whether the write happened. A manual retry can create a duplicate because the protocol has no stable message ID.

The socket send and receive timeouts are approximately five seconds per blocking I/O call. The program uses the operating system's behavior for a blocking `connect`, so connecting to an unreachable address can take longer. There is no offline queue. The receiving instance must be running to accept a network message.

## Windows and Linux implementation details

`Network.c` uses `#ifdef _WIN32` to select the small set of platform-specific calls. The shared functions build the same IPv4 addresses, parse the same discovery datagrams, and read and write the same TCP frame.

| Operation | Windows | Linux |
| --- | --- | --- |
| Socket initialization | `WSAStartup` requests Winsock 2.2. | Socket calls are available through the system libraries. |
| Socket handle and invalid value | `SOCKET` and `INVALID_SOCKET`. | Integer file descriptor and `-1`. |
| Close a socket | `closesocket`. | `close`. |
| Bind a listener | `SO_EXCLUSIVEADDRUSE` reserves the address and port. | `SO_REUSEADDR` on the TCP listener helps a new process bind after restart. The UDP socket uses the default bind behavior. |
| Start workers | `_beginthreadex`, then close the handle to the running thread. | `pthread_create`, then `pthread_detach`. |
| Measure deadlines | `GetTickCount64`. | `clock_gettime(CLOCK_MONOTONIC, ...)`. |
| Set I/O timeouts | A millisecond `DWORD` value. | A `timeval` with seconds and microseconds. |
| Send to a peer that has disconnected | Winsock returns an error. | `MSG_NOSIGNAL` lets `send` report the error without terminating the process with `SIGPIPE`. |
| Guard registry and mailbox access | Named Windows mutex `Local\TawTawMailboxes`. | An advisory exclusive `flock` on `.tawtaw.lock` in the working directory. |

The Windows link option `-lws2_32` resolves Winsock functions. The Linux option `-pthread` enables POSIX thread support for compilation and linking. [Microsoft Winsock initialization](https://learn.microsoft.com/en-us/windows/win32/winsock/initializing-winsock) · [Linux send manual](https://man7.org/linux/man-pages/man2/send.2.html)

### How locking prevents competing writes

The terminal thread can update a mailbox or account registry at the same time that a receiver thread is trying to save a message. A lock makes a protected operation run alone. For example, when a thread counts mailbox records and then appends, both steps run together so another writer cannot choose the same next number in between.

The Windows mutex can serialize TawTaw processes in the same Windows session. On Linux, every acquisition opens the same `.tawtaw.lock` pathname in the working directory and obtains its own open file description. That detail matters because `flock` locks attach to an open file description. The winning thread retains its own descriptor in thread-local storage until `unlock_mailboxes` closes it. Linux closes a process's descriptors on exit. The empty lock file can remain in the directory between runs. Leave it in place while TawTaw is running so all workers keep referring to the same file. [Linux flock manual](https://man7.org/linux/man-pages/man2/flock.2.html)

The menu can wait for the lock, TCP receive waits briefly, and UDP discovery skips its current request if the lock is already held. Each machine locks only its own files. On the host and VM, TCP carries the message between independent mailboxes.

## Design limitations and possible improvements

| Current behavior | Consequence or improvement |
| --- | --- |
| Messages travel as plaintext and are saved in plaintext. | Use demo data on a trusted network. TLS and protected storage would address separate transport and storage needs. |
| The receiver checks the recipient and the sender field's syntax. | A claimed sender name carries no cryptographic proof. Authenticated sessions or signed messages could provide identity verification. |
| Password storage uses a fast, unsalted 32-bit hash. | Use a modern password hashing function with unique salts and a migration plan. |
| Account and message data are text files. | Linear scans suit small mailboxes. A database with indexed accounts and transactions would improve large mailboxes and coordinated updates. |
| Editing and deletion rewrite local files, including through `temp.txt`. | Multiple file operations create points where a failure can leave a partially applied update. Checked writes, atomic replacement, and transactions would improve recovery. |
| Legacy menu input uses a mix of `scanf`, `fgets`, and newline consumption. | A common line reader and numeric parser could make invalid input and end-of-input handling consistent across menus. |
| The TCP listener handles one accepted connection at a time. | A slow peer can delay others. A bounded worker pool or event-driven listener could increase capacity and an overall timeout could limit each session. |
| The protocol has one message per connection and lacks message IDs. | It has no automatic retry, offline queue, duplicate suppression, or read receipts. Each of those features calls for explicit protocol state. |
| Month, day, hour, and minute are stored locally. | Absolute timestamps with a timezone would allow reliable ordering across hosts and years. The current date filters also cap February at 28 days. |
| IPv4 discovery uses limited broadcasts and depends on local account names. | Direct addressing is useful on VM networks. Wider discovery would need an explicit directory or another routing design. |
| Usernames also become filenames. | Case differences and reserved names can behave differently across filesystems. Separating account identifiers from storage paths would prevent those collisions. |

## Questions to practice

**Is the project client–server or peer-to-peer?** Each transfer uses a client socket and a server socket. Every running instance can perform both roles and owns its own accounts. The overall architecture is peer-to-peer.

**Why were changes needed for a Linux VM?** A Linux VM runs Linux system calls. The original network code used Winsock, Windows thread startup, and a Windows mutex. The port provides Linux socket calls, POSIX threads, and a Linux file lock while keeping the wire format compatible.

**Why can two processes bind port 5050 on one physical PC?** The VM has its own operating system and network stack. It has its own address and listening socket. Two listeners trying to bind the same wildcard address and port inside the same operating system would compete for that bind.

**Why use a host-only adapter?** It gives the guest and Windows host a network in common and keeps the demo traffic on that virtual network. Both sides can use a private IPv4 address on the same subnet.

**Which address do you type?** Type the receiving account name followed by `@` and the receiver's host-only IPv4. To send from Windows to Linux, use the guest IP. Reverse the addresses for the reply.

**Why use TCP and UDP on the same project?** TCP gives ordered, reliable byte delivery for message contents and the reply. UDP makes it possible to broadcast a short discovery query before learning the recipient's unicast IPv4 address.

**Does TCP preserve the application's message boundaries?** TCP delivers a stream of bytes. TawTaw supplies a two-byte length prefix and uses `transfer` to finish short reads and writes. The length prefix directs the receiver to the end of the frame.

**Why use `htons` and `ntohs`?** They specify a shared byte order for the two-byte header. Both sides can recover the same length even when their CPUs represent integers differently in memory.

**Why avoid sending `sizeof(lettre)` bytes?** The native structure can contain padding, a platform-dependent `long`, machine-order integers, and a local timestamp and record number. The protocol specifies four text fields and a fixed-width header so its bytes have the same meaning on both systems.

**Why use NUL between fields on the network and a colon in the file?** The TCP frame reserves a NUL as the terminator for each C string. The local text file uses a readable delimiter with a fixed parsing format. Validation protects both formats.

**What happens if a username exists locally and on the VM?** A bare username first checks the local account registry. An explicit `username@IPv4` selects the specified receiver, even if the name also exists locally.

**What happens if two machines answer discovery?** The first valid reply supplies a candidate IP. If another valid reply names a different address, discovery is ambiguous and requires a direct address.

**Can the recipient be logged out?** Yes. The listener is started before the welcome menu and the receiver looks up the account in `Account.txt`. Leave TawTaw running.

**Why is the UI not automatically updated?** The background worker appends the message to disk. `viewbox` prints a fresh snapshot each time it is called.

**Does `Y` mean the recipient read the message?** It means the receiver accepted and appended it. Reading the inbox is independent. A lost acknowledgment can leave delivery uncertain.

**How do inbox and outbox differ in the file?** They are views of the same file. The inbox filter matches the logged-in user as destination and the outbox filter matches that user as source.

**Where does the message number come from?** `count_message` returns the existing line count plus one. `append_message` uses it for the next local record. Deletion rewrites the surviving records with consecutive numbers. A number can differ on the sender and receiver because their file histories differ.

**Why use a lock for messages and accounts?** The menu and the background receiver can access the same files. The lock holds related operations such as lookup, counting, and append together. It also coordinates file rewrites with delivery.

**Is the file lock shared between Windows and the VM?** Each instance uses a lock for its local data. The host and guest exchange messages by TCP and use separate working directories.

**Is password hashing encryption?** A hash maps input to a fixed-size value and is checked by recalculating it. Encryption uses a key and can be reversed with the appropriate key. The app compares decimal hash values at login.

**What does a Windows 32-bit hash have to do with a 64-bit PC?** It is the width of the C type, independent of the advertised CPU width. Choosing `uint32_t` explicitly makes the wraparound and resulting hash portable.

**Can a username establish the sender's identity?** The program uses the source name as a displayed label. The protocol checks its syntax and does not authenticate the remote account. A secure version would require proof tied to the sender.

**What happens when the receiver is closed?** A direct connection fails or times out. TawTaw has no offline queue. If the receiver is open and saves the message successfully, the sender can add its outbox copy.

**What is the time complexity?** Registration and lookup scan the account file. Appending a message scans the current mailbox to number the new record. Viewing or deleting scans the mailbox records once per selected operation. Memory use per parsed message is bounded by the fixed field sizes.

**What would you improve first?** In a classroom demo, prioritize a reliable network setup and clear error reporting. For use with real data, prioritize authenticated encrypted communication and proper password hashing. A database and stable message IDs would then improve storage integrity and retry behavior.

## Suggested code walkthrough

1. Open [Tawtaw.c](Tawtaw.c). Show that `start_network` runs before the first welcome menu and that the send menu calls `sendMessage`.
2. Open [account.c](account.c) and [Level2.c](Level2.c). Trace `Connection`, `hash`, and `existe_login`. Explain why the code can locate an account while the user is logged out.
3. Open [Message.c](Message.c). Show the split on `@`, the choice between local and remote delivery, and when the sender copy is appended.
4. Open [Network.c](Network.c). Follow `deliver_message` on the sender, then `receive_message` on the receiver. Draw the length, four NUL-terminated fields, and response byte.
5. Open [Message.h](Message.h). Show how the format strings define the on-disk record and where that record includes the locally assigned timestamp and number.
6. Send one message from Windows to Linux and one back. Show the received copies through the inbox and explain the acknowledgment, then explain how to diagnose a firewall or address problem if the demo uses another machine.
