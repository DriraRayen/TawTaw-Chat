# TawTaw Chat

TawTaw is a Windows terminal messaging app with account-based inboxes and outboxes. It uses Winsock TCP to deliver messages between PCs on the same local network.

## Build on Windows

With MinGW-w64 GCC installed, run this from the project directory in PowerShell.

```powershell
gcc Tawtaw.c Message.c Level2.c account.c Affichage.c Network.c -o TawTaw.exe -lws2_32
.\TawTaw.exe
```

## Send a message between two PCs

1. Open TawTaw on both Windows PCs on the same local network. Each person creates an account on their own PC. Use distinct usernames.
2. On the sender's PC, log in and choose **3 ? Send a message**. Enter just the recipient's username, for example `alice`, then enter the subject and message. TawTaw checks for a local account first, then looks for the username on the network.
3. On the recipient's PC, log in and choose **4 ? Check your Messages**, then **4 ? View my INBOX**. The sender's copy appears in their outbox.

Keep TawTaw open on the receiving PC. The recipient can stay logged out. If Windows Firewall prompts you, allow access on the private network. Automatic discovery uses UDP port **5050**, and delivery uses TCP port **5050**. Messages travel in plaintext.

If the network blocks discovery or multiple PCs reply for the same username, enter `username@IPv4` to select a specific PC. Run `ipconfig` on that PC to find its IPv4 address.

## Author

**Rayen Drira**  
   Computer Engineering Student | Exploring IoT & Cybersecurity | Scout Leader 🏕️ 
   [GitHub Profile](https://github.com/RayenDrira)
