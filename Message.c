#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "account.h"
#include "Level2.h"
#include "Affichage.h"
#include "Message.h"
#include "Network.h"

int count_message(char Filename[])
{
    FILE *fichier;
    int nmbr=1;
    char ligne[sizeof(lettre)+10];
    fichier=fopen(Filename,"r");
    if (!fichier)
        return nmbr;
    while (fgets(ligne, sizeof(lettre)+10, fichier) != NULL) 
    {
        nmbr++;
    }
    fclose(fichier);
    return nmbr;
}

void deleteMessage(compte Account,int rep){
    FILE *inBOX,*temp;
    char subject[MAX_LENGTH_SUBJECT],destinataire[MAX_LENGTH_LOGIN];
    lettre message;
    int existe,secure_subject;
    int a=1,n;


    inBOX=fopen(Account.Filename,"r+");
    if (inBOX == NULL) {
        printf("Error occurred while opening the file");
        exit(EXIT_FAILURE);
    }

    temp=fopen("temp.txt","w");
    if (temp== NULL) {
        printf("Error occurred while opening the file");
        exit(EXIT_FAILURE);
    }
    switch (rep)
    {
    case 2:
        
        do{
            printf("Enter the subject: ");
            fgets(subject,MAX_LENGTH_SUBJECT,stdin);
            strtok(subject,"\n");
            secure_subject=secure_login(subject);
            if (secure_subject==1){
                printf(ANSI_COLOR_RED " !! The subject must have at least 4 characters. !!\n");
                printf(ANSI_COLOR_RESET);
            }else if(secure_subject==2){
                printf(ANSI_COLOR_RED " !! The subject must not contain special characters !!\n");
                printf(ANSI_COLOR_RESET);
            }else if(secure_subject==3){
                printf(ANSI_COLOR_RED " !! The subject must not contain spaces !!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while(secure_subject!=0);
        
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, message.source, message.destinataire, message.sujet, message.content,&message.month,&message.day,&message.hour,&message.min, &message.nmbre) == 9)
        { 
            message.nmbre=a;
            if (strcmp(subject,message.sujet)!=0){
                fprintf(temp, MESSAGE_FORMAT_OUT, message.source, message.destinataire, message.sujet, message.content,message.month,message.day,message.hour,message.min, message.nmbre);
                a=message.nmbre+1;
            }
        }
        break;
    case 3:
        printf("Enter the other username: ");
        if (!fgets(destinataire, sizeof(destinataire), stdin)) {
            rep = 100;
            break;
        }
        destinataire[strcspn(destinataire, "\n")] = '\0';
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, message.source, message.destinataire, message.sujet, message.content,&message.month,&message.day,&message.hour,&message.min, &message.nmbre) == 9)
        {
            message.nmbre=a;
            if (strcmp(destinataire,message.destinataire)!=0 && strcmp(message.source,destinataire)!=0){
                fprintf(temp, MESSAGE_FORMAT_OUT, message.source, message.destinataire, message.sujet, message.content,message.month,message.day,message.hour,message.min, message.nmbre);
                a=message.nmbre+1;
            }
        }
        break;
    case 4:
        do{
            printf("Enter the number of the message you want to delete: ");
            scanf("%d",&n);
            fgetc(stdin);
            existe=count_message(Account.Filename);
            if(existe<n){
                printf(ANSI_COLOR_RED " !! The message does not exist !!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while(existe<n);
        
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, message.source, message.destinataire, message.sujet, message.content,&message.month,&message.day,&message.hour,&message.min, &message.nmbre) == 9)
        {
            message.nmbre=a;
            if (message.nmbre!=n){ 
                fprintf(temp, MESSAGE_FORMAT_OUT, message.source, message.destinataire, message.sujet, message.content,message.month,message.day,message.hour,message.min, message.nmbre);
                a=message.nmbre+1;
            }
            else{
                n=0;
            }
        }
        break;
    case 5: //INBOX
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, message.source, message.destinataire, message.sujet, message.content,&message.month,&message.day,&message.hour,&message.min, &message.nmbre) == 9)
        {
            message.nmbre=a;
            if(strcmp(Account.login,message.destinataire)!=0){
                fprintf(temp, MESSAGE_FORMAT_OUT, message.source, message.destinataire, message.sujet, message.content,message.month,message.day,message.hour,message.min, message.nmbre);
                a=message.nmbre+1;
            }
            else{
                n=0;
            }
        }
        break;
    case 6://OUTBOX
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, message.source, message.destinataire, message.sujet, message.content,&message.month,&message.day,&message.hour,&message.min, &message.nmbre) == 9)
        {
            message.nmbre=a;
            if(strcmp(Account.login,message.source)!=0){
                fprintf(temp, MESSAGE_FORMAT_OUT, message.source, message.destinataire, message.sujet, message.content,message.month,message.day,message.hour,message.min, message.nmbre);
                a=message.nmbre+1;
            }
            else{
                n=0;
            }
        }
        break;
    case 7://DAY
        int j,m;
        printf("Enter the date (MONTH, DAY) \n");
        do{
            printf("Enter the month: ");
            scanf("%d",&m);
            if(m<1|| m>12){
                printf(ANSI_COLOR_RED " !! The date is incorrect. 1 < month < 12 !!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while(m<1|| m>12);
        do{
            printf("Enter the day:");
            scanf("%d",&j);
            fgetc(stdin);
            if( ((m==4 || m==6 ||m==9 || m==11)&&(j<1 || j>30) )||((m==2) && (j<1 || j>28)) || j<1 || j>31){
                printf(ANSI_COLOR_RED " !! The date is incorrect. 1 < day < 31 (or 30, or 28 depending on the month) !!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while( ((m==4 || m==6 ||m==9 || m==11)&&(j<1 || j>30) )||((m==2) && (j<1 || j>28)) || j<1 || j>31);
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, message.source, message.destinataire, message.sujet, message.content,&message.month,&message.day,&message.hour,&message.min, &message.nmbre) == 9)
        {
            message.nmbre=a;
            if(m!=message.month || j!=message.day){
                fprintf(temp, MESSAGE_FORMAT_OUT, message.source, message.destinataire, message.sujet, message.content,message.month,message.day,message.hour,message.min, message.nmbre);
                a=message.nmbre+1;
            }
            else{
                n=0;
            }
        }
        break;
    }
    fclose(temp);
    fclose(inBOX);

    if(rep!=100){
        remove(Account.Filename);
        rename("temp.txt",Account.Filename);
        printf(ANSI_COLOR_YELLOW "< The message(s) has/have been successfully deleted >\n");
        printf(ANSI_COLOR_RESET);
        END_PAGE();
    }
}

void AFFICHE_MESSAGE(long champ1,int champ6,int champ7,int champ8,int champ9,char champ2[],char champ3[],char champ4[],char champ5[]){
    printf("Message: %ld\n",champ1);
    printf("%s\t", champ2);
    printf("----> %s\n", champ3);
    printf("Subject: %s\n", champ4);
    printf("Content:%s\n", champ5);
    printf(TIME_FORMAT,champ6,champ7,champ8,champ9);
    printf("\n");
}

void viewbox(int rep,char Filename[],char login[]){
    FILE *inBOX;
    lettre inMessage;
    char subject[MAX_LENGTH_SUBJECT];
    int secure_subject;

    inBOX=fopen(Filename, "r");
    if (!inBOX) {
        puts("Could not open your mailbox.");
        return;
    }
    inMessage.nmbre=0;

    switch (rep)
    {
    case 2:
        do{
            printf("Enter the subject: ");
            fgets(subject,MAX_LENGTH_SUBJECT,stdin);
            strtok(subject,"\n");
            secure_subject=secure_login(subject);
            if (secure_subject==1){
                printf(ANSI_COLOR_RED "\n !! The subject must have at least 4 characters !!\n");
                printf(ANSI_COLOR_RESET);
            }else if(secure_subject==2){
                printf(ANSI_COLOR_RED "\n !! The subject must not contain special characters !!\n");
                printf(ANSI_COLOR_RESET);
            }else if(secure_subject==3){
                printf(ANSI_COLOR_RED "\n !! The subject must not contain spaces !!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while(secure_subject!=0);
        printf("\nHere are all the messages on the subject of %s: \n\n",subject);
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, inMessage.source, inMessage.destinataire, inMessage.sujet, inMessage.content,&inMessage.month,&inMessage.day,&inMessage.hour,&inMessage.min, &inMessage.nmbre) == 9)
        {
            if(strcmp(subject,inMessage.sujet)==0){
                AFFICHE_MESSAGE(inMessage.nmbre,inMessage.month,inMessage.day,inMessage.hour,inMessage.min,inMessage.source,inMessage.destinataire,inMessage.sujet,inMessage.content);
            }
        }
    break;
    case 3:
        printf("Enter the other username: ");
        if (!fgets(subject, sizeof(subject), stdin))
            break;
        subject[strcspn(subject, "\n")] = '\0';
        printf("\nHere are all the messages with %s:\n\n",subject);
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, inMessage.source, inMessage.destinataire, inMessage.sujet, inMessage.content,&inMessage.month,&inMessage.day,&inMessage.hour,&inMessage.min, &inMessage.nmbre) == 9)
        {
            if(strcmp(subject,inMessage.destinataire)==0 || strcmp(subject,inMessage.source)==0){
                AFFICHE_MESSAGE(inMessage.nmbre,inMessage.month,inMessage.day,inMessage.hour,inMessage.min,inMessage.source,inMessage.destinataire,inMessage.sujet,inMessage.content);
            }
        }
    break;
    case 4://INBOX
        printf("\nHere are all the messages from your INBOX:\n\n");
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, inMessage.source, inMessage.destinataire, inMessage.sujet, inMessage.content,&inMessage.month,&inMessage.day,&inMessage.hour,&inMessage.min, &inMessage.nmbre) == 9)
        {
            if(strcmp(login,inMessage.destinataire)==0){
                AFFICHE_MESSAGE(inMessage.nmbre,inMessage.month,inMessage.day,inMessage.hour,inMessage.min,inMessage.source,inMessage.destinataire,inMessage.sujet,inMessage.content);
            }
        }
    break;
    case 5://OUTBOX
        printf("\nHere are all the messages from your OUTBOX:\n\n");
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, inMessage.source, inMessage.destinataire, inMessage.sujet, inMessage.content,&inMessage.month,&inMessage.day,&inMessage.hour,&inMessage.min, &inMessage.nmbre) == 9)
        {
            if(strcmp(login,inMessage.source)==0){
                AFFICHE_MESSAGE(inMessage.nmbre,inMessage.month,inMessage.day,inMessage.hour,inMessage.min,inMessage.source,inMessage.destinataire,inMessage.sujet,inMessage.content);
            }
        }
    break;
    case 6://Per Day
        int j,m;
        printf("Enter the date (MONTH, DAY) \n");
        do{
            printf("Enter the month: ");
            scanf("%d",&m);
            if(m<1|| m>12){
                printf(ANSI_COLOR_RED " !! The date is incorrect. 1 < month < 12 !!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while(m<1|| m>12);
        do{
            printf("Enter the day: ");
            scanf("%d",&j);
            fgetc(stdin);
            if( ((m==4 || m==6 ||m==9 || m==11)&&(j<1 || j>30) )||((m==2) && (j<1 || j>28)) || j<1 || j>31){
                printf(ANSI_COLOR_RED " !! The date is incorrect. 1 < day < 31 (or 30, or 28 depending on the month).!!\n");
                printf(ANSI_COLOR_RESET);
            }
        }while( ((m==4 || m==6 ||m==9 || m==11)&&(j<1 || j>30) )||((m==2) && (j<1 || j>28)) || j<1 || j>31);
        printf("\nHere are all the messages from the date: %d/%d \n\n",m,j);
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, inMessage.source, inMessage.destinataire, inMessage.sujet, inMessage.content,&inMessage.month,&inMessage.day,&inMessage.hour,&inMessage.min, &inMessage.nmbre) == 9)
        {
            if(m==inMessage.month && j==inMessage.day){
                AFFICHE_MESSAGE(inMessage.nmbre,inMessage.month,inMessage.day,inMessage.hour,inMessage.min,inMessage.source,inMessage.destinataire,inMessage.sujet,inMessage.content);
            }
        }
    break;
    default :
        printf("\n Here are your messages :\n\n");
        while (fscanf(inBOX, MESSAGE_FORMAT_IN, inMessage.source, inMessage.destinataire, inMessage.sujet, inMessage.content,&inMessage.month,&inMessage.day,&inMessage.hour,&inMessage.min, &inMessage.nmbre) == 9)
        {
            AFFICHE_MESSAGE(inMessage.nmbre,inMessage.month,inMessage.day,inMessage.hour,inMessage.min,inMessage.source,inMessage.destinataire,inMessage.sujet,inMessage.content);
        }
    }
    if(rep!=2){
    printf(ANSI_COLOR_YELLOW "you have %ld total messages",inMessage.nmbre);
    printf(ANSI_COLOR_RESET);
    }
    fclose(inBOX);
}

void stamp_message(lettre *message)
{
    time_t now = time(NULL);
    struct tm date;
#ifdef _WIN32
    if (localtime_s(&date, &now) != 0)
        return;
#else
    if (!localtime_r(&now, &date))
        return;
#endif
    message->month = date.tm_mon + 1;
    message->day = date.tm_mday;
    message->hour = date.tm_hour;
    message->min = date.tm_min;
}

int append_message(char filename[], lettre *message)
{
    message->nmbre = count_message(filename);
    FILE *mailbox = fopen(filename, "a");
    if (!mailbox)
        return 0;

    int written = fprintf(mailbox, MESSAGE_FORMAT_OUT,
                          message->source, message->destinataire,
                          message->sujet, message->content, message->month,
                          message->day, message->hour, message->min, message->nmbre);
    return fclose(mailbox) == 0 && written > 0;
}

static int prompt_message_field(const char *prompt, char *field, int capacity)
{
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(field, capacity, stdin))
        return 0;

    char *newline = strchr(field, '\n');
    if (newline) {
        *newline = '\0';
        return 1;
    }

    int ch = getchar();
    if (ch == '\n' || ch == EOF)
        return 1;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
    puts("That field is too long. Please start the message again.");
    return 0;
}

void sendMessage(char login[], char Filename[])
{
    lettre message = {0};
    char address[MAX_LENGTH_LOGIN + 16];
    strcpy(message.source, login);

    if (!prompt_message_field("Enter your recipient username: ",
                              address, sizeof(address)))
        return;

    char *ip = strchr(address, '@');
    if (ip)
        *ip++ = '\0';

    if (strlen(address) >= sizeof(message.destinataire) || secure_login(address)) {
        puts("Enter a valid recipient username.");
        return;
    }
    char discovered_ip[16];
    if (!ip && !existe_login(address)) {
        puts("Looking for the recipient on the local network...");
        fflush(stdout);
        if (!discover_recipient(address, discovered_ip))
            return;
        ip = discovered_ip;
    }
    strcpy(message.destinataire, address);

    do {
        if (!prompt_message_field("Enter the subject: ", message.sujet, sizeof(message.sujet)))
            return;
        if (!secure_login(message.sujet))
            break;
        puts("Use at least 4 letters or digits in the subject.");
    } while (1);

    do {
        if (!prompt_message_field("Enter the content: ", message.content, sizeof(message.content)))
            return;
        if (*message.content && secure_CONTENT(message.content) &&
            strcspn(message.content, "\r\t") == strlen(message.content))
            break;
        puts("Enter a nonempty message without colons or tabs.");
    } while (1);
    stamp_message(&message);

    if (ip && !deliver_message(ip, &message))
        return;

    lock_mailboxes();
    int delivered = ip != NULL;
    if (!ip && existe_login(message.destinataire)) {
        char filename[MAX_LENGTH_FILENAME];
        create_Filename(filename, message.destinataire);
        delivered = append_message(filename, &message);
    }
    int copied = delivered && ((!ip && strcmp(login, message.destinataire) == 0) ||
                               append_message(Filename, &message));
    unlock_mailboxes();

    if (delivered) {
        printf(ANSI_COLOR_YELLOW " < Your Message has been sent successfully >\n" ANSI_COLOR_RESET);
        if (!copied)
            puts("Could not save a copy in your outbox.");
    } else {
        puts("Could not save the message in the recipient's inbox.");
    }
}
