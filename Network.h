#ifndef NETWORK_H
#define NETWORK_H

void start_network(void);
int discover_recipient(const char *username, char ip[16]);
int deliver_message(const char *ip, const lettre *message);
void lock_mailboxes(void);
void unlock_mailboxes(void);

#endif
