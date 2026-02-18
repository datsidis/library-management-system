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

    char line[512];
    while (fgets(line, sizeof(line), fp)) {

        if (line[0] == '#' || line[0] == '\n') continue;

        line[strcspn(line, "\n")] = 0;

        /* S <slots> */
        if (line[0] == 'S') {
            int slots;
            if (sscanf(line, "S %d", &slots) == 1) {
                SLOTS = slots;
                printf("DONE\n");
            }

        /* G <gid> "<name>" */
        } else if (line[0] == 'G') {
            int gid;
            char name[NAME_MAX];
            if (sscanf(line, "G %d %63[^\n]", &gid, name) == 2) {
                trim_quotes(name);
                insert_genre(&library, gid, name);
                printf("DONE\n");
            }

        /* BK <bid> <gid> "<title>" */
        } else if (strncmp(line, "BK", 2) == 0) {
            int bid, gid;
            char title[TITLE_MAX];
            if (sscanf(line, "BK %d %d %127[^\n]", &bid, &gid, title) == 3) {
                trim_quotes(title);
                insert_book(&library, bid, gid, title);
                printf("DONE\n");
            }

        /* M <sid> "<name>" */
        } else if (line[0] == 'M') {
            int sid;
            char name[NAME_MAX];
            if (sscanf(line, "M %d %63[^\n]", &sid, name) == 2) {
                trim_quotes(name);
                insert_member(&library, sid, name);
                printf("DONE\n");
            }

        /* L <sid> <bid> */
        } else if (line[0] == 'L') {
            int sid, bid;
            if (sscanf(line, "L %d %d", &sid, &bid) == 2) {
                loan_book(&library, sid, bid);
                printf("DONE\n");
            }

        /* R <sid> <bid> <score|NA> <status> */
        } else if (line[0] == 'R') {
            int sid, bid;
            char score_str[16], status[16];
            int score = -1;
            if (sscanf(line, "R %d %d %15s %15s", &sid, &bid, score_str, status) == 4) {
                if (strcmp(score_str, "NA") != 0) {
                    score = atoi(score_str);
                } else {
                    score = -1; /* σημαίνει NA */
                }
                return_book(&library, sid, bid, score, status);
                printf("DONE\n");
            }

        /* D : Phase 1 display */
        } else if (line[0] == 'D') {
            display_books(&library);
            printf("DONE\n");

        /* PG <gid> : debug print genre */
        } else if (strncmp(line, "PG", 2) == 0) {
            int gid;
            if (sscanf(line, "PG %d", &gid) == 1) {
                print_genre(&library, gid);
            }

        /* PM <sid> : debug print member loans */
        } else if (strncmp(line, "PM", 2) == 0) {
            int sid;
            if (sscanf(line, "PM %d", &sid) == 1) {
                print_member_loans(&library, sid);
            }

        /* PD : debug print display */
        } else if (strncmp(line, "PD", 2) == 0) {
            print_display(&library);

        /* F <title> : search by title using BookIndex */
        } else if (line[0] == 'F') {
            char title[TITLE_MAX];
            if (sscanf(line, "F %127[^\n]", title) == 1) {
                trim_quotes(title);
                find_and_print_book_by_title(&library, title);
            }

        /* TOP <k> : print k top books from RecommendationHeap */
        } else if (strncmp(line, "TOP", 3) == 0) {
            int k;
            if (sscanf(line, "TOP %d", &k) == 1) {
                print_top_books(&library, k);
            }

        /* AM : print most active members */
        } else if (strncmp(line, "AM", 2) == 0) {
            print_active_members(&library);

        /* U <bid> "<new_title>" : update book title */
        } else if (line[0] == 'U') {
            int bid;
            char title[TITLE_MAX];
            if (sscanf(line, "U %d %127[^\n]", &bid, title) == 2) {
                trim_quotes(title);
                update_book_title(&library, bid, title);
            }

        /* X : print system stats */
        } else if (line[0] == 'X') {
            print_system_stats(&library);

        /* BF : free all data structures */
        } else if (strncmp(line, "BF", 2) == 0) {
            free_library(&library);
            printf("DONE\n");
        }
    }

    fclose(fp);
    return 0;
}