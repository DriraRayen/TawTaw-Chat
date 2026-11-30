#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <process.h>
#else
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/file.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "account.h"
#include "Level2.h"
#include "Message.h"
#include "Network.h"

#define CHAT_PORT 5050
#define PAYLOAD_CAPACITY (MAX_LENGTH_LOGIN * 2 + MAX_LENGTH_SUBJECT + MAX_LENGTH_CONTENT)

#ifdef _WIN32
typedef SOCKET chat_socket;
typedef int address_size;
#define BAD_SOCKET INVALID_SOCKET
#define close_socket closesocket
#define WORKER_RESULT unsigned __stdcall
#define SEND_FLAGS 0

static HANDLE mailbox_mutex;
#else
typedef int chat_socket;
typedef socklen_t address_size;
#define BAD_SOCKET (-1)
#define close_socket close
#define WORKER_RESULT void *
#define SEND_FLAGS MSG_NOSIGNAL

static _Thread_local int mailbox_lock_fd = -1;
#endif

static int network_ready;

static uint64_t monotonic_ms(void)
{
#ifdef _WIN32
    return GetTickCount64();
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
#endif
}

static int try_lock_mailboxes(int timeout_ms)
{
#ifdef _WIN32
    DWORD acquired = WaitForSingleObject(mailbox_mutex, timeout_ms < 0 ? INFINITE : (DWORD)timeout_ms);
    return acquired == WAIT_OBJECT_0 || acquired == WAIT_ABANDONED;
#else
    int fd = open(".tawtaw.lock", O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (fd < 0)
        return 0;

    // Each acquisition opens its own file description, including across threads.
    int operation = timeout_ms < 0 ? LOCK_EX : LOCK_EX | LOCK_NB;
    uint64_t deadline = timeout_ms > 0 ? monotonic_ms() + timeout_ms : 0;
    const struct timespec pause = {0, 10 * 1000000};
    while (flock(fd, operation) != 0) {
        if (errno == EINTR)
            continue;
        if (timeout_ms <= 0 || errno != EWOULDBLOCK || monotonic_ms() >= deadline) {
            close(fd);
            return 0;
        }
        nanosleep(&pause, NULL);
    }
    mailbox_lock_fd = fd;
    return 1;
#endif
}

void lock_mailboxes(void)
{
    if (!try_lock_mailboxes(-1)) {
        fputs("Could not lock mailbox files. Check that the working directory is writable.\n", stderr);
        exit(EXIT_FAILURE);
    }
}

void unlock_mailboxes(void)
{
#ifdef _WIN32
    ReleaseMutex(mailbox_mutex);
#else
    close(mailbox_lock_fd);
    mailbox_lock_fd = -1;
#endif
}

static int start_worker(WORKER_RESULT (*worker)(void *), void *context)
{
#ifdef _WIN32
    HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, worker, context, 0, NULL);
    if (!thread)
        return 0;
    CloseHandle(thread);
#else
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, context) != 0)
        return 0;
    pthread_detach(thread);
#endif
    return 1;
}

static int transfer(chat_socket peer, char *buffer, int remaining, int sending)
{
    while (remaining > 0) {
        int count = sending ? send(peer, buffer, remaining, SEND_FLAGS)
                            : recv(peer, buffer, remaining, 0);
#ifndef _WIN32
        if (count < 0 && errno == EINTR)
            continue;
#endif
        if (count <= 0)
            return 0;
        buffer += count;
        remaining -= count;
    }
    return 1;
}

static void set_timeouts(chat_socket peer)
{
#ifdef _WIN32
    DWORD timeout = 5000;
#else
    struct timeval timeout = {5, 0};
#endif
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

static char receive_message(chat_socket peer)
{
    uint16_t header;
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

    if (!try_lock_mailboxes(1000))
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

static WORKER_RESULT listen_for_messages(void *context)
{
    chat_socket listener = *(chat_socket *)context;
    for (;;) {
        chat_socket peer = accept(listener, NULL, NULL);
        if (peer == BAD_SOCKET) {
#ifndef _WIN32
            if (errno == EINTR || errno == ECONNABORTED)
                continue;
#endif
            break;
        }

        set_timeouts(peer);
        char result = receive_message(peer);
        transfer(peer, &result, 1, 1);
        close_socket(peer);
    }
    close_socket(listener);
    return 0;
}

static WORKER_RESULT listen_for_discovery(void *context)
{
    chat_socket socket_fd = *(chat_socket *)context;
    for (;;) {
        struct sockaddr_in sender;
        address_size sender_size = sizeof(sender);
        char username[MAX_LENGTH_LOGIN];
        int length = recvfrom(socket_fd, username, sizeof(username), 0,
                              (struct sockaddr *)&sender, &sender_size);
        if (length < 0) {
#ifdef _WIN32
            int error = WSAGetLastError();
            if (error == WSAEMSGSIZE || error == WSAECONNRESET)
                continue;
#else
            if (errno == EINTR)
                continue;
#endif
            break;
        }
        if ((size_t)length >= sizeof(username))
            continue;
        username[length] = '\0';
        if (strlen(username) != (size_t)length || secure_login(username))
            continue;

        if (!try_lock_mailboxes(0))
            continue;
        int found = existe_login(username);
        unlock_mailboxes();
        if (found)
            sendto(socket_fd, username, length, 0, (struct sockaddr *)&sender, sender_size);
    }
    close_socket(socket_fd);
    return 0;
}

static void set_listener_options(chat_socket listener, int type)
{
    int enabled = 1;
#ifdef _WIN32
    (void)type;
    setsockopt(listener, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               (const char *)&enabled, sizeof(enabled));
#else
    // Permit a TCP listener to restart while old connections expire.
    // The UDP discovery port is reserved by one process per host.
    if (type == SOCK_STREAM)
        setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));
#endif
}

static void start_discovery(struct sockaddr_in address)
{
    static chat_socket socket_fd;
    socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket_fd != BAD_SOCKET) {
        set_listener_options(socket_fd, SOCK_DGRAM);
        if (bind(socket_fd, (struct sockaddr *)&address, sizeof(address)) == 0 &&
            start_worker(listen_for_discovery, &socket_fd))
            return;
        close_socket(socket_fd);
    }
    puts("Automatic username discovery could not start on this PC.");
}

int discover_recipient(const char *username, char ip[16])
{
    chat_socket query = network_ready ? socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP) : BAD_SOCKET;
    if (query == BAD_SOCKET) {
        puts("Could not search the local network.");
        return 0;
    }

    int descriptor_count = 0;
#ifndef _WIN32
    if (query >= FD_SETSIZE) {
        close_socket(query);
        puts("Could not search the local network.");
        return 0;
    }
    descriptor_count = query + 1;
#endif
    int broadcast = 1;
    struct sockaddr_in destination = {0};
    destination.sin_family = AF_INET;
    destination.sin_port = htons(CHAT_PORT);
    destination.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    int length = (int)strlen(username);
    if (setsockopt(query, SOL_SOCKET, SO_BROADCAST, (const char *)&broadcast,
                   sizeof(broadcast)) < 0 ||
        sendto(query, username, length, 0, (struct sockaddr *)&destination,
               sizeof(destination)) != length) {
        close_socket(query);
        puts("Could not search the local network.");
        return 0;
    }

    struct in_addr match = {0};
    int ambiguous = 0;
    uint64_t deadline = monotonic_ms() + 1200;
    uint64_t now;
    while ((now = monotonic_ms()) < deadline) {
        long remaining = (long)(deadline - now);
        struct timeval timeout = {remaining / 1000, (remaining % 1000) * 1000};
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(query, &readable);
        if (select(descriptor_count, &readable, NULL, NULL, &timeout) <= 0)
            break;

        struct sockaddr_in sender;
        address_size sender_size = sizeof(sender);
        char reply[MAX_LENGTH_LOGIN + 1];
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
    close_socket(query);
    if (ambiguous) {
        puts("More than one PC has that username. Enter username@IPv4 to choose one.");
    } else if (match.s_addr && inet_ntop(AF_INET, &match, ip, 16)) {
        return 1;
    } else {
        puts("No open TawTaw app with that username replied on the local network.");
    }
    return 0;
}

void start_network(void)
{
    static chat_socket listener;
#ifdef _WIN32
    mailbox_mutex = CreateMutexA(NULL, FALSE, "Local\\TawTawMailboxes");
    if (!mailbox_mutex) {
        fputs("Could not initialize mailbox access.\n", stderr);
        exit(EXIT_FAILURE);
    }

    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        puts("Could not initialize Windows networking.");
        return;
    }
#endif
    network_ready = 1;

    listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == BAD_SOCKET) {
        puts("Could not open the TCP listener.");
        return;
    }
    set_listener_options(listener, SOCK_STREAM);

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(CHAT_PORT);
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) == 0 &&
        listen(listener, SOMAXCONN) == 0 &&
        start_worker(listen_for_messages, &listener)) {
        start_discovery(address);
        return;
    }
    printf("Could not listen on TCP port %d. If another TawTaw window is open, keep it running to receive network messages.\n", CHAT_PORT);
    close_socket(listener);
}

int deliver_message(const char *ip, const lettre *message)
{
    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(CHAT_PORT);
    if (inet_pton(AF_INET, ip, &address.sin_addr) != 1) {
        puts("Enter the recipient's IPv4 address after @.");
        return 0;
    }
    chat_socket peer = network_ready ? socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) : BAD_SOCKET;
    if (peer == BAD_SOCKET) {
        puts("Could not open a network connection.");
        return 0;
    }

    set_timeouts(peer);
    char payload[PAYLOAD_CAPACITY];
    int length = snprintf(payload, sizeof(payload), "%s%c%s%c%s%c%s",
                          message->source, 0, message->destinataire, 0,
                          message->sujet, 0, message->content) + 1;
    uint16_t header = htons((uint16_t)length);
    char result = 0;
    int connected = connect(peer, (struct sockaddr *)&address, sizeof(address)) == 0;
    if (connected && transfer(peer, (char *)&header, sizeof(header), 1) &&
        transfer(peer, payload, length, 1))
        transfer(peer, &result, 1, 0);
    close_socket(peer);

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
