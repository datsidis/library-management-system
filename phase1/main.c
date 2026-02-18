#include "library.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void trim_quotes(char* str) {
    int len = strlen(str);
    if (len >= 2 && str[0] == '"' && str[len - 1] == '"') {
        memmove(str, str + 1, len - 2);
        str[len - 2] = '\0';
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: %s <input-file>\n", argv[0]);
        return 1;
    }

    FILE* fp = fopen(argv[1], "r");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {

        if (line[0] == '#' || line[0] == '\n') continue;


        line[strcspn(line, "\n")] = 0;

        if (line[0] == 'S') {
            int slots;
            if (sscanf(line, "S %d", &slots) == 1) {
                SLOTS = slots;
                printf("DONE\n");
            }
        } else if (line[0] == 'G') {
            int gid;
            char name[NAME_MAX];
            if (sscanf(line, "G %d %63[^\n]", &gid, name) == 2) {
                trim_quotes(name);
                insert_genre(&library, gid, name);
                printf("DONE\n");
            }
        } else if (strncmp(line, "BK", 2) == 0) {
            int bid, gid;
            char title[TITLE_MAX];
            if (sscanf(line, "BK %d %d %127[^\n]", &bid, &gid, title) == 3) {
                trim_quotes(title);
                insert_book(&library, bid, gid, title);
                printf("DONE\n");
            }
        } else if (line[0] == 'M') {
            int sid;
            char name[NAME_MAX];
            if (sscanf(line, "M %d %63[^\n]", &sid, name) == 2) {
                trim_quotes(name);
                insert_member(&library, sid, name);
                printf("DONE\n");
            }
        } else if (line[0] == 'L') {
            int sid, bid;
            if (sscanf(line, "L %d %d", &sid, &bid) == 2) {
                loan_book(&library, sid, bid);
                printf("DONE\n");
            }
        } else if (line[0] == 'R') {
            int sid, bid;
            char score_str[16], status[16];
            int score = -1;
            if (sscanf(line, "R %d %d %15s %15s", &sid, &bid, score_str, status) == 4) {
                if (strcmp(score_str, "NA") != 0) {
                    score = atoi(score_str);
                }
                return_book(&library, sid, bid, score, status);
                printf("DONE\n");
            }
        } else if (line[0] == 'D') {
            display_books(&library);
            printf("DONE\n");
        } else if (strncmp(line, "PG", 2) == 0) {
            int gid;
            if (sscanf(line, "PG %d", &gid) == 1) {
                print_genre(&library, gid);
            }
        } else if (strncmp(line, "PM", 2) == 0) {
            int sid;
            if (sscanf(line, "PM %d", &sid) == 1) {
                print_member_loans(&library, sid);
            }
        } else if (strncmp(line, "PD", 2) == 0) {
            print_display(&library);
        }
    }

    fclose(fp);
    return 0;
}
