#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "account.h"
#include "Level2.h"
#include "Affichage.h"



//Account Inputs
char *create_Filename(char chaine[],char base[]){
    strcpy(chaine,base);
    strcat(chaine,".txt");
    return chaine;
}
void saisir_account(int mode, compte *Account)
{
    if (mode != 2) {
        printf("Enter your login: ");
        if (!fgets(Account->login, MAX_LENGTH_ACC, stdin))
            Account->login[0] = '\0';
        Account->login[strcspn(Account->login, "\r\n")] = '\0';
    }
    if (mode != 1) {
        printf("Enter your password: ");
        if (!fgets(Account->mot_de_passe, MAX_LENGTH_ACC, stdin))
            Account->mot_de_passe[0] = '\0';
        Account->mot_de_passe[strcspn(Account->mot_de_passe, "\r\n")] = '\0';
    }
}

//Hash
uint32_t hash(const compte *Tawtaw) {
    uint32_t value = 5381;
    const signed char *password = (const signed char *)Tawtaw->mot_de_passe;
    while (*password)
        value = value * UINT32_C(33) + (uint32_t)*password++;
    return value;
}
//Control Input
int existe_login(char login[])
{
    FILE *fichier;
    char ligne[MAX_LENGTH_ACC * 2 + 1];
    fichier = fopen("Account.txt", "r");
    if (!fichier)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier)) {
        char *separator = strchr(ligne, ':');
        if (separator) {
            *separator = '\0';
            if (strcmp(login, ligne) == 0) {
                fclose(fichier);
                return 1;
            }
        }
    }
    fclose(fichier);
    return 0; // Unique login 
}
int secure_login(char login[])
{
    if (strlen(login) < 4) {
        return 1; // False login
    }

    // Check if login contains spaces
    if (strchr(login, ' ') != NULL) {
        return 3; // False login
    }

    // Check if login contains special characters including ':'
    for (int i = 0; login[i] != '\0'; i++) {
        if (!isalnum((unsigned char)login[i]) || login[i] == ':') {
            return 2; // False login
        }
    }

    // If all conditions are met, return true for a valid login
    return 0;
}
int secure_mot_de_passe(char mot_de_passe[])
{
    int u=0,l=0,s=0,n=0;
    size_t len=strlen(mot_de_passe);
    if(len<8){
        return 6;
    }
    for(size_t i=0;i<len;i++){
        unsigned char ch = (unsigned char)mot_de_passe[i];
        if(ch==' ')
            return 1;
        if(!isalnum(ch)){
            s++;
        }
        if(isupper(ch)){
            u++;
        }
        if(islower(ch)){
            l++;
        }
        if(isdigit(ch)){
            n++;
        }
    }
    if (s == 0) 
        return 2; // Password does not contain special characters
    if (u == 0)
        return 3; // Password does not contain uppercase letters
    if (l == 0) 
        return 4; // Password does not contain lowercase letters
    if (n == 0)
        return 5; // Password does not contain numbers
    return 0;//Password secure
}
int secure_CONTENT(char content[])
{
    return strchr(content, ':') == NULL;
}

//Verifiying the user
int verify_password(compte *Account){
    compte new_Account;
    for(int i=1;i<4;i++){
        saisir_account(2,&new_Account);
        if(strcmp(new_Account.mot_de_passe,Account->mot_de_passe)!=0){
            printf(ANSI_COLOR_RED " !! The password is incorrect !!\n");
            printf(ANSI_COLOR_BLACK" *You have %d attempts left before being automatically disconnected.* \n",3-i);
            printf(ANSI_COLOR_RESET);
        }else{
            printf("\n");
            return 1;
        }
    }
    return 0;
}

