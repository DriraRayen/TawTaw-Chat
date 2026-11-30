# TawTaw Chat

TawTaw is a terminal messaging app for Windows and Linux. It stores accounts and mailboxes in local text files. Two running instances can exchange messages over IPv4, including a Windows host and a Linux virtual machine on the same PC.

The [TawTaw technical and presentation guide](TAWTAW_GUIDE.md) walks through the source code, the Windows and Linux demo, and questions you may be asked about the implementation.

## Build on Windows

With MinGW-w64 GCC installed, run this from the project directory in PowerShell.

```powershell
gcc -std=c11 -Wall -Wextra Tawtaw.c Message.c Level2.c account.c Affichage.c Network.c -o TawTaw.exe -lws2_32
.\TawTaw.exe
```

## Build on Linux

With GCC installed, run this from the project directory in your Linux terminal.

```bash
gcc -std=c11 -Wall -Wextra -pthread Tawtaw.c Message.c Level2.c account.c Affichage.c Network.c -o tawtaw
./tawtaw
```

## Send between Windows and a Linux VM

1. Attach the VM to a host-only network. VMware Workstation calls its default host-only network **VMnet1**. VirtualBox calls this mode **Host-only Adapter**. [VMware network modes](https://knowledge.broadcom.com/external/article?legacyId=1006480) · [VirtualBox networking](https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/networkingdetails.html)
2. Find the IPv4 address on the host-only interface with `ipconfig` on Windows and `ip -4 -br address` on Linux. Use separate working directories and create one account per side, such as `winuser` and `linuser`.
3. Keep both instances open. On Windows, log in, choose **3 → Send a message**, and enter `linuser@<Linux-IPv4>`. From Linux, reply using `winuser@<Windows-IPv4>`. Substitute the actual address without angle brackets.
4. On the receiving side, choose **4 → Check your Messages**, then **4 → View my INBOX**. Open the inbox again to show newly received messages.

Direct delivery uses TCP port **5050**. If either firewall blocks the connection, allow inbound TCP **5050** on that side for the host-only peer. For automatic username discovery, both sides also need UDP **5050** and a network that passes broadcasts.

## Other ways to address a recipient

Enter just a username to look for a local account first, then search the local network by UDP broadcast. Enter `username@IPv4` to contact a specific machine directly. The receiving app can stay at the welcome menu and accept messages for any registered account on that instance.

Messages are stored and transmitted in plaintext. Use a trusted network and demonstration data.

## Author

**Rayen Drira**  
   Computer Engineering Student | Exploring IoT & Cybersecurity | Scout Leader 🏕️ 
   [GitHub Profile](https://github.com/RayenDrira)
