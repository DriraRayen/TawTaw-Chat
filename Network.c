#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "account.h"
#include "Level2.h"
#include "Message.h"
#include "Network.h"

#define CHAT_PORT 5050
#define PAYLOAD_CAPACITY (MAX_LENGTH_LOGIN * 2 + MAX_LENGTH_SUBJECT + MAX_LENGTH_CONTENT)

static HANDLE mailbox_mutex;
static int winsock_ready;

void lock_mailboxes(void)
{
    WaitForSingleObject(mailbox_mutex, INFINITE);
}

void unlock_mailboxes(void)
{
    ReleaseMutex(mailbox_mutex);
}

static int transfer(SOCKET peer, char *buffer, int remaining, int sending)
{
    while (remaining > 0) {
        int count = sending ? send(peer, buffer, remaining, 0)
                            : recv(peer, buffer, remaining, 0);
        if (count <= 0)
            return 0;
        buffer += count;
        remaining -= count;
    }
    return 1;
}

static void set_timeouts(SOCKET peer)
{
    DWORD timeout = 5000;
    setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));
    setsockopt(peer, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout, sizeof(timeout));
}

static int copy_field(char **cursor, char *end, char *field, size_t capacity)
{
    size_t length = 0;
    while (*cursor < end && **cursor != '\0') {
        unsigned char ch = (unsigned char)**cursor;
        if (ch < 32 || ch == 127 || ch == ':' || length + 1 >= capacity)
            return 0;
        field[length++] = *(*cursor)++;
    }
    if (*cursor == end || length == 0)
        return 0;

    field[length] = '\0';
    (*cursor)++;
    return 1;
}

static char receive_message(SOCKET peer)
{
    unsigned short header;
    char payload[PAYLOAD_CAPACITY];
    if (!transfer(peer, (char *)&header, sizeof(header), 0))
        return 'I';

    int length = ntohs(header);
    if (length == 0 || (size_t)length > sizeof(payload) || !transfer(peer, payload, length, 0))
        return 'I';

    lettre message = {0};
    char *cursor = payload, *end = payload + length;
    if (!copy_field(&cursor, end, message.source, sizeof(message.source)) ||
        !copy_field(&cursor, end, message.destinataire, sizeof(message.destinataire)) ||
        !copy_field(&cursor, end, message.sujet, sizeof(message.sujet)) ||
        !copy_field(&cursor, end, message.content, sizeof(message.content)) ||
        cursor != end || secure_login(message.source) || secure_login(message.destinataire) ||
        secure_login(message.sujet))
        return 'I';

    DWORD acquired = WaitForSingleObject(mailbox_mutex, 1000);
    if (acquired != WAIT_OBJECT_0 && acquired != WAIT_ABANDONED)
        return 'B';

    char result = 'U';
    if (existe_login(message.destinataire)) {
        char filename[MAX_LENGTH_FILENAME];
        create_Filename(filename, message.destinataire);
        stamp_message(&message);
        result = append_message(filename, &message) ? 'Y' : 'E';
    }
    unlock_mailboxes();
    return result;
}

static unsigned __stdcall listen_for_messages(void *context)
{
    SOCKET listener = *(SOCKET *)context;
    for (;;) {
        SOCKET peer = accept(listener, NULL, NULL);
        if (peer == INVALID_SOCKET)
            break;

        set_timeouts(peer);
        char result = receive_message(peer);
        transfer(peer, &result, 1, 1);
        closesocket(peer);
    }
    closesocket(listener);
    return 0;
}

static unsigned __stdcall listen_for_discovery(void *context)
{
    SOCKET socket_fd = *(SOCKET *)context;
    for (;;) {
        struct sockaddr_in sender;
        int sender_size = sizeof(sender);
        char username[MAX_LENGTH_LOGIN];
        int length = recvfrom(socket_fd, username, sizeof(username) - 1, 0,
                              (struct sockaddr *)&sender, &sender_size);
        if (length == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAEMSGSIZE || WSAGetLastError() == WSAECONNRESET)
                continue;
            break;
        }
        username[length] = '\0';
        if (strlen(username) != (size_t)length || secure_login(username))
            continue;

        DWORD acquired = WaitForSingleObject(mailbox_mutex, 0);
        if (acquired != WAIT_OBJECT_0 && acquired != WAIT_ABANDONED)
            continue;
        int found = existe_login(username);
        unlock_mailboxes();
        if (found)
            sendto(socket_fd, username, length, 0, (struct sockaddr *)&sender, sender_size);
    }
    closesocket(socket_fd);
    return 0;
}

static void start_discovery(struct sockaddr_in address)
{
    static SOCKET socket_fd;
    socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_fd != INVALID_SOCKET) {
        BOOL exclusive = TRUE;
        setsockopt(socket_fd, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                   (const char *)&exclusive, sizeof(exclusive));
        if (bind(socket_fd, (struct sockaddr *)&address, sizeof(address)) == 0) {
            HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, listen_for_discovery,
                                                    &socket_fd, 0, NULL);
            if (thread) {
                CloseHandle(thread);
                return;
            }
        }
        closesocket(socket_fd);
    }
    puts("Automatic username discovery could not start on this PC.");
}

int discover_recipient(const char *username, char ip[16])
{
    SOCKET query = winsock_ready ? socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP) : INVALID_SOCKET;
    if (query == INVALID_SOCKET) {
        puts("Could not search the local network.");
        return 0;
    }

    BOOL broadcast = TRUE;
    struct sockaddr_in destination = {0};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(CHAT_PORT);
    destination.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    int length = (int)strlen(username);
    if (setsockopt(query, SOL_SOCKET, SO_BROADCAST, (const char *)&broadcast,
                   sizeof(broadcast)) == SOCKET_ERROR ||
        sendto(query, username, length, 0, (struct sockaddr *)&destination,
               sizeof(destination)) != length) {
        closesocket(query);
        puts("Could not search the local network.");
        return 0;
    }

    struct in_addr match = {0};
    int ambiguous = 0;
    ULONGLONG deadline = GetTickCount64() + 1200;
    ULONGLONG now;
    while ((now = GetTickCount64()) < deadline) {
        long remaining = (long)(deadline - now);
        struct timeval timeout = {remaining / 1000, (remaining % 1000) * 1000};
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(query, &readable);
        if (select(0, &readable, NULL, NULL, &timeout) <= 0)
            break;

        struct sockaddr_in sender;
        int sender_size = sizeof(sender);
        char reply[MAX_LENGTH_LOGIN];
        int received = recvfrom(query, reply, sizeof(reply), 0,
                                (struct sockaddr *)&sender, &sender_size);
        if (received != length || sender.sin_port != htons(CHAT_PORT) ||
            memcmp(reply, username, length) != 0)
            continue;
        if (match.s_addr && match.s_addr != sender.sin_addr.s_addr) {
            ambiguous = 1;
            break;
        }
        match = sender.sin_addr;
    }
    closesocket(query);
    if (ambiguous) {
        puts("More than one PC has that username. Enter username@IPv4 to choose one.");
    } else if (match.s_addr && InetNtopA(AF_INET, &match, ip, 16)) {
        return 1;
    } else {
        puts("No open TawTaw app with that username replied on the local network.");
    }
    return 0;
}

void start_network(void)
{
    static SOCKET listener;
    mailbox_mutex = CreateMutexA(NULL, FALSE, "Local\\TawTawMailboxes");
    if (!mailbox_mutex) {
        fputs("Could not initialize mailbox access.\n", stderr);
        exit(EXIT_FAILURE);
    }

    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
        return;
    winsock_ready = 1;

    listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET)
        return;

    BOOL exclusive = TRUE;
    setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               (const char *)&exclusive, sizeof(exclusive));

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(CHAT_PORT);
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) == 0 &&
        listen(listener, SOMAXCONN) == 0) {
        HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, listen_for_messages, &listener, 0, NULL);
        if (thread) {
            CloseHandle(thread);
            start_discovery(address);
            return;
        }
    }
    printf("Could not listen on TCP port %d. If another TawTaw window is open, keep it running to receive network messages.\n", CHAT_PORT);
    closesocket(listener);
}

int deliver_message(const char *ip, const lettre *message)
{
    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(CHAT_PORT);
    if (InetPtonA(AF_INET, ip, &address.sin_addr) != 1) {
        puts("Enter the recipient's IPv4 address after @.");
        return 0;
    }
    SOCKET peer = winsock_ready ? socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) : INVALID_SOCKET;
    if (peer == INVALID_SOCKET) {
        puts("Could not open a network connection.");
        return 0;
    }

    set_timeouts(peer);
    char payload[PAYLOAD_CAPACITY];
    int length = snprintf(payload, sizeof(payload), "%s%c%s%c%s%c%s",
                          message->source, 0, message->destinataire, 0,
                          message->sujet, 0, message->content) + 1;
    unsigned short header = htons((unsigned short)length);
    char result = 0;
    int connected = connect(peer, (struct sockaddr *)&address, sizeof(address)) == 0;
    if (connected && transfer(peer, (char *)&header, sizeof(header), 1) &&
        transfer(peer, payload, length, 1))
        transfer(peer, &result, 1, 0);
    closesocket(peer);

    switch (result) {
    case 'Y': return 1;
    case 'U': puts("The recipient account does not exist on that PC."); break;
    case 'B': puts("The recipient's mailbox is busy. Try again shortly."); break;
    case 'I': puts("The recipient's app rejected the message format."); break;
    case 'E': puts("The recipient's app could not save the message."); break;
    default:
        puts(connected ? "The recipient's app did not confirm delivery."
                       : "Could not reach TawTaw on the recipient's PC.");
    }
    return 0;
}
