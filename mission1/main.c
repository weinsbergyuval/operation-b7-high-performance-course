#include "decoder.h"
#include <string.h>
#include <stdio.h>

#define MAX_LINE 200


int main(void){
    /*
     * TODO: read lines with fgets until EOF, remove \n and optional \r,
     * call process_transmission, count both outcomes, and print the summary.
     */
    char line[MAX_LINE + 3]; //200 +  \n, \r, and \0
    int recovered = 0, rejected = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\r\n")] = '\0'; // returns index of the first \r or \n, and replaces it with \0
        if (process_transmission(line)) {
            recovered++;
        } else {
            rejected++;
        }
    }
    printf("Recovered: %d | Rejected: %d\n", recovered, rejected);
    return 0;

}

