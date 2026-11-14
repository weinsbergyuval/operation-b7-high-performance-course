#include "decoder.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#define MAX_LINE 200
#define MAX_MESSAGE 160
#define MAX_SENDER 24

int decode_message(const char *encoded, int shift, char *decoded, size_t capacity)
{
    /* TODO: validate, reverse the full string, and undo the shift. */
    if (encoded == NULL || decoded == NULL) {
        return 0;
    }
    if (shift < 0 || shift > 25) {
        return 0;
    }
    size_t n = strlen(encoded);
    if (capacity < n+1) {
        return 0;
    }
    for (size_t i=0; i<n; i++){
        char c = encoded[i];
        if ((c < 'A' || c>'Z') && (c != '_')){
            return 0;
        }
    }
    for (size_t i=0; i<n; i++){
        char c = encoded[n-1-i];
        if (c == '_') {
            decoded[i] = c;
        }else{
            /* Map letter to 0-25, shift back, add 26 to avoid a negative, wrap with %26, map back to 'A'-'Z'. */
            decoded[i] = (char)((c - 'A' - shift + 26) % 26 + 'A');
        }
    }
    decoded[n] = '\0';
    return 1;
}



int calculate_checksum(const char *message)
{
    /* TODO: sum decoded characters modulo 97. */
    if (message == NULL){
        return -1;
    }
    int sum = 0;
    size_t len = strlen(message);
    for (size_t i=0; i<len; i++){
        sum += message[i];
    }
    return sum % 97;
}

//helper functions for test-b
static int is_all_digits(const char *s){
    if (s == NULL){
        return 0;
    }
    if (s[0] == '\0'){
        return 0;
    }

    for (size_t i=0; s[i] != '\0'; i++){
        if (s[i] < '0' || s[i] > '9'){
            return 0;
        }
    }
    return 1;
}

static int to_number(const char *s){
    int num = 0;
    for (size_t i=0; s[i] != '\0'; i++){
        num = num * 10 + (s[i] - '0'); //s[i] - '0' = regular number
        if (num > 1000) {
            return -1;     // too big - the range checks will reject it
        }
    }
    return num;
}

static int is_valid_chars(const char *s){
    if (s == NULL){
        return 0;
    }
    for (size_t i=0; s[i] != '\0'; i++){
        if ((s[i] < 'A' || s[i] > 'Z') && s[i] != '_'){ // only A-Z and _ allowed
            return 0;
        }
    }
    return 1;
}



int process_transmission(const char *line)
{
    /* TODO: parse, validate, decode, verify, and print one record. */
    //SENDER | KEY | CHECKSUM | ENCRYPTED_MESSAGE
    if (line == NULL){
        puts("[INVALID]");
        return 0;
    }
    //check for three seperators exactly and no whitespace
    int seperators = 0;
    size_t len = strlen(line);
    for (size_t i = 0; i < len ; i++) {
        char c = line[i];
        if (c == '|') {
            seperators++;
        }
        if (isspace((unsigned char)c)) { // is c whitespace?
            puts("[INVALID]");
            return 0;
        }
    }
    if (seperators != 3) {   
        puts("[INVALID]");
        return 0;
    }
    
    if (len > MAX_LINE) {
    puts("[INVALID]");
    return 0;
    }

    char buffer[MAX_LINE + 1];
    strcpy(buffer, line); //copies line to buffer

    char *sender   = strtok(buffer, "|");   // "TEST"
    char *key      = strtok(NULL, "|");     // "3"
    char *checksum = strtok(NULL, "|");     // "49"
    char *message  = strtok(NULL, "|");     // "F_ROOHK"

    if (sender == NULL || key == NULL || checksum == NULL || message == NULL) {
        puts("[INVALID]");
        return 0;
    }
    //block 0 
    size_t sender_len = strlen(sender);
    if (sender_len < 1 || sender_len > MAX_SENDER || !is_valid_chars(sender)) {
        puts("[INVALID]");
        return 0;
    }
    size_t message_len = strlen(message);
    if (message_len < 1 || message_len > MAX_MESSAGE || !is_valid_chars(message)) {
        puts("[INVALID]");
        return 0;
    }

    //block 1
    if (!is_all_digits(key)) { puts("[INVALID]"); return 0; }
    int shift = to_number(key);
    if (shift < 0 || shift > 25) { puts("[INVALID]"); return 0; }

    //block 2
    if (strlen(checksum) != 2 || !is_all_digits(checksum)) { puts("[INVALID]"); return 0; }
    int expected = to_number(checksum);
    if (expected > 96) { puts("[INVALID]"); return 0; }

    //block 3
    char decoded[MAX_MESSAGE + 1];
    if (!decode_message(message, shift, decoded, sizeof decoded)) { puts("[INVALID]"); return 0; }

    //block 4
    if (calculate_checksum(decoded) != expected) { puts("[INVALID]"); return 0; }

    printf("[%s] %s\n", sender, decoded);
    return 1;
}




int decode_advanced(const char *encoded, const int *keys, size_t key_count, char *decoded, size_t capacity)
{
    /* Optional TODO. */
    (void)encoded;
    (void)keys;
    (void)key_count;
    (void)decoded;
    (void)capacity;
    return 0;
}

