/* =========================
   Κοινά & βοηθητικά
   ========================= */
#ifndef LIBRARY_H
#define LIBRARY_H

#include <stddef.h>
#include <stdio.h>    // για printf
#include <stdlib.h>   // για malloc, free, exit
#include <string.h>   // για strncpy, strcmp
#include <math.h>     // για floor

#define TITLE_MAX 128
#define NAME_MAX  64

/*  Παγκόσμια θέση προβολών (ορίζεται από την εντολή S <slots>)
    Φροντίστε να το κάνετε define στο αντίστοιχο .c αρχείο, ως
    int SLOTS;
*/
extern int SLOTS;

/* -----------------------------------------
   LOAN: ενεργός δανεισμός (unsorted, O(1) insert/remove)
   Λίστα ανά Member με χρήση sentinel node.
   ----------------------------------------- */
typedef struct loan {
    int sid;            /* member id (ιδιοκτήτης της λίστας) */
    int bid;            /* book id που έχει δανειστεί */
    struct loan *next;  /* επόμενος δανεισμός του μέλους */
} loan_t;

/* -----------------------------------------
   BOOK: βιβλίο
   - Ανήκει σε ακριβώς ένα Genre (gid)
   - Συμμετέχει στη διπλά συνδεδεμένη λίστα του Genre,
     ταξινομημένη φθίνοντα κατά avg.
   ----------------------------------------- */
typedef struct book {
    int  bid;                         /* book id (μοναδικό) */
    int  gid;                         /* genre id (ιδιοκτησία λίστας) */
    char title[TITLE_MAX];

    /* Στατιστικά δημοτικότητας */
    int sum_scores;                   /* άθροισμα έγκυρων βαθμολογιών */
    int n_reviews;                    /* πλήθος έγκυρων βαθμολογιών */
    int avg;                          /* cache: floor(sum_scores / n_reviews); 0 αν n_reviews=0 */
    int lost_flag;                    /* 1 αν δηλωμένο lost, αλλιώς 0 */

    /* Διπλά συνδεδεμένη λίστα του genre, ταξινομημένη κατά avg (desc). */
    struct book *prev;
    struct book *next;

    /* Προαιρετικό: συνδέσεις σε global ευρετήρια αν κρατήσετε (όχι απαραίτητο) */
    // struct book *next_global;         /* π.χ. unsorted λίστα όλων των βιβλίων */
} book_t;

/* -----------------------------------------
   MEMBER: μέλος βιβλιοθήκης
   - Κρατά unsorted λίστα ενεργών δανεισμών (loan_t) με χρήση sentinel node
   ----------------------------------------- */
typedef struct member {
    int  sid;                         /* member id (μοναδικό) */
    char name[NAME_MAX];

    /* Λίστα ενεργών δανεισμών:
       Uns. singly-linked με sentinel node:
       - Εισαγωγή: O(1) push-front
       - Διαγραφή γνωστού bid: O(1) αν κρατάτε prev pointer στη σάρωση */
    loan_t* loans;

    /* Μονοσυνδεδεμένη λίστα όλων των μελών ταξινομημένη κατά sid */
    struct member *next;
} member_t;

/* -----------------------------------------
   GENRE: κατηγορία βιβλίων
   - Κρατά ΔΙΠΛΑ συνδεδεμένη λίστα ΒΙΒΛΙΩΝ ταξινομημένη κατά avg (desc)
   - Κρατά και το αποτέλεσμα της τελευταίας D (display) για εκτύπωση PD
   ----------------------------------------- */
typedef struct genre {
    int  gid;                         /* genre id (μοναδικό) */
    char name[NAME_MAX];

    /* διπλά συνδεδεμένη λίστα βιβλίων ταξινομημένη κατά avg φθίνουσα. */
    book_t* books;
    int lost_count;
    int invalid_count;

    /* Αποτέλεσμα τελευταίας κατανομής D: επιλεγμένα βιβλία για προβολή.
       Αποθηκεύουμε απλώς pointers στα book_t (δεν αντιγράφουμε δεδομένα). */
    int slots;            /* πόσα επιλέχθηκαν για προβολή σε αυτό το genre */
    book_t **display;     /* δυναμικός πίνακας με pointers στα επιλεγμένα βιβλία για προβολή */

    /* Μονοσυνδεδεμένη λίστα όλων των genres ταξινομημένη κατά gid (για εύκολη σάρωση). */
    struct genre *next;
} genre_t;

/* -----------------------------------------
   LIBRARY: κεντρικός "ρίζας"
   - Κρατά λίστα Genres (sorted by gid)
   - Κρατά λίστα Members (sorted by sid)
   ----------------------------------------- */
typedef struct library {
    genre_t  *genres;     /* κεφαλή λίστας genres (sorted by gid) */
    member_t *members;    /* διπλά συνδεδεμένη λίστα μελών (sorted by sid) */
    // book_t   *books;      /* unsorted λίστα όλων των books (ευκολία αναζήτησης) — προαιρετικό */
} library_t;

/* =========================
   ΒΟΗΘΗΤΙΚΕΣ ΣΥΜΒΑΣΕΙΣ & INVARIANTS
   =========================

   ΕΙΣΑΓΩΓΗ βιβλίου σε genre (μετά από αλλαγή avg):
   - Επανατοποθέτηση με τοπικές αλλαγές δεικτών (O(hops)):
     1) Αφαιρείς το βιβλίο από την τωρινή θέση (splice-out).
     2) Σαρώνεις προς τα πάνω/κάτω μέχρι να βρεις τοπική θέση ως προς avg.
     3) Εισάγεις (splice-in) πριν από τον πρώτο κόμβο με avg < δικό μου.

   DISPLAY (αποτέλεσμα D):
   - Πριν τρέξει νέα D, απελευθερώνεις την προηγούμενη μνήμη (free genre->display),
     και θέτεις display=NULL, display_count=0 σε όλα τα genres.
   - Η D ΓΕΜΙΖΕΙ τον πίνακα display ανά genre με έως seats(g) pointers.

   ΠΟΛΥΠΛΟΚΟΤΗΤΕΣ:
   - Insert loan: O(1)
   - Return book με έγκυρο score: ενημέρωση sum/n/avg (O(1)) + επανατοποθέτηση σε genre (O(hops))
   - Υπολογισμός D: μία σάρωση όλης της λίστας κάθε genre για points (O(#books_in_genre))
     + ταξινόμηση remainders (O(#genres log #genres))
     + επιλογή κορυφαίων ανά genre (γραμμική στα seats(g)).
*/


int SLOTS = 0;
library_t library = {NULL, NULL};

#endif

/* insert a new genre into the library sorted by gid */
void insert_genre(library_t* lib, int gid, const char* name) {
    if (!lib) return;

    genre_t* prev = NULL;
    genre_t* curr = lib->genres;

    while (curr && curr->gid < gid) {
        prev = curr;
        curr = curr->next;
    }

    if (curr && curr->gid == gid) return; /* already exists */

    genre_t* g = malloc(sizeof(genre_t));
    if (!g) { perror("malloc"); exit(1); }

    g->gid = gid;
    strncpy(g->name, name, NAME_MAX - 1);
    g->name[NAME_MAX - 1] = '\0';
    g->books = NULL;
    g->lost_count = 0;
    g->invalid_count = 0;
    g->slots = 0;
    g->display = NULL;
    g->next = curr;

    if (prev) prev->next = g;
    else lib->genres = g;
}

/* insert a new book into its genre sorted by avg descending */
void insert_book(library_t* lib, int bid, int gid, const char* title) {
    if (!lib) return;

    genre_t* g = lib->genres;
    while (g && g->gid != gid) g = g->next;
    if (!g) return;

    book_t* curr = g->books;
    while (curr) {
        if (curr->bid == bid) return; /* already exists */
        curr = curr->next;
    }

    book_t* b = malloc(sizeof(book_t));
    if (!b) { perror("malloc"); exit(1); }

    b->bid = bid;
    b->gid = gid;
    strncpy(b->title, title, TITLE_MAX - 1);
    b->title[TITLE_MAX - 1] = '\0';
    b->sum_scores = 0;
    b->n_reviews = 0;
    b->avg = 0;
    b->lost_flag = 0;
    b->prev = NULL;
    b->next = NULL;

    book_t* prev = NULL;
    curr = g->books;
    while (curr && curr->avg >= b->avg) {
        prev = curr;
        curr = curr->next;
    }

    b->next = curr;
    b->prev = prev;
    if (curr) curr->prev = b;
    if (prev) prev->next = b;
    else g->books = b;
}

/* insert a new member sorted by sid, initialize loan sentinel */
void insert_member(library_t* lib, int sid, const char* name) {
    if (!lib) return;

    member_t* prev = NULL;
    member_t* curr = lib->members;

    while (curr && curr->sid < sid) {
        prev = curr;
        curr = curr->next;
    }

    if (curr && curr->sid == sid) return; /* already exists */

    member_t* m = malloc(sizeof(member_t));
    if (!m) { perror("malloc"); exit(1); }

    m->sid = sid;
    strncpy(m->name, name, NAME_MAX - 1);
    m->name[NAME_MAX - 1] = '\0';

    /* create sentinel loan node */
    m->loans = malloc(sizeof(loan_t));
    if (!m->loans) { perror("malloc"); exit(1); }
    m->loans->sid = sid;
    m->loans->bid = -1;
    m->loans->next = NULL;

    m->next = curr;
    if (prev) prev->next = m;
    else lib->members = m;
}

/* find a book by bid in all genres */
book_t* find_book(library_t* lib, int bid) {
    genre_t* g = lib->genres;
    while (g) {
        book_t* b = g->books;
        while (b) {
            if (b->bid == bid) return b;
            b = b->next;
        }
        g = g->next;
    }
    return NULL;
}

/* create a new loan for a member if not already loaned */
void loan_book(library_t* lib, int sid, int bid) {
    if (!lib) return;

    member_t* m = lib->members;
    while (m && m->sid != sid) m = m->next;
    if (!m) return;

    book_t* b = find_book(lib, bid);
    if (!b) return;

    /* Check if already loaned */
    loan_t* ln = m->loans->next;
    while (ln) {
        if (ln->bid == bid) return;
        ln = ln->next;
    }

    /* Append to end to maintain FIFO order */
    loan_t* newl = malloc(sizeof(loan_t));
    if (!newl) { perror("malloc"); exit(1); }
    newl->sid = sid;
    newl->bid = bid;
    newl->next = NULL;

    /* Find last node */
    loan_t* last = m->loans;
    while (last->next) last = last->next;
    last->next = newl;
}

/* find a loan in member's list */
loan_t* find_loan(member_t* m, int bid, loan_t** prev_out) {
    loan_t* prev = m->loans; /* sentinel */
    loan_t* curr = m->loans->next;
    while (curr) {
        if (curr->bid == bid) {
            if (prev_out) *prev_out = prev;
            return curr;
        }
        prev = curr;
        curr = curr->next;
    }
    return NULL;
}

/* reposition book in genre after avg update */
void reposition_book(book_t* b, genre_t* g) {
    if (!b || !g) return;

    /* remove book from current position */
    if (b->prev) b->prev->next = b->next;
    else g->books = b->next;
    if (b->next) b->next->prev = b->prev;

    book_t* prev = NULL;
    book_t* curr = g->books;
    while (curr && curr->avg >= b->avg) {
        prev = curr;
        curr = curr->next;
    }

    /* insert book at new position */
    b->prev = prev;
    b->next = curr;
    if (curr) curr->prev = b;
    if (prev) prev->next = b;
    else g->books = b;
}

/* return a book, update score or mark lost */
void return_book(library_t* lib, int sid, int bid, int score, const char* status) {
    if (!lib) return;

    member_t* m = lib->members;
    while (m && m->sid != sid) m = m->next;
    if (!m) return;

    loan_t* prev_loan = NULL;
    loan_t* ln = find_loan(m, bid, &prev_loan);
    if (!ln) return;

    book_t* b = find_book(lib, bid);
    genre_t* g = lib->genres;
    while (g && b && g->gid != b->gid) g = g->next;

    if (strcmp(status, "lost") == 0) {
        if (b) b->lost_flag = 1;
        if (g) g->lost_count++;
        prev_loan->next = ln->next;
        free(ln);
        return;
    }

    if (strcmp(status, "ok") == 0 && (score < 0 || score > 10)) {
        if (g) g->invalid_count++;
        prev_loan->next = ln->next;
        free(ln);
        return;
    }

    if (strcmp(status, "ok") == 0) {
        if (b) {
            b->n_reviews++;
            b->sum_scores += score;
            b->avg = (int)floor((double)b->sum_scores / b->n_reviews);
            if (g) reposition_book(b, g);
        }
        prev_loan->next = ln->next;
        free(ln);
        return;
    }

    /* delete loan if unknown status */
    prev_loan->next = ln->next;
    free(ln);
}

/* clear the previous display array */
void clear_display(genre_t* g) {
    if (!g) return;
    if (g->display) free(g->display);
    g->display = NULL;
    g->slots = 0;
}

/* compute and fill display arrays for each genre */
void display_books(library_t* lib) {
    if (!lib || SLOTS <= 0) return;

    /* clear old display */
    genre_t* g = lib->genres;
    while (g) { clear_display(g); g = g->next; }

    /* compute points per genre */
    int total_points = 0;
    g = lib->genres;
    while (g) {
        int points = 0;
        for (book_t* b = g->books; b; b = b->next)
            if (b->n_reviews > 0 && !b->lost_flag) points += b->sum_scores;
        g->slots = points; /* temporarily store points */
        total_points += points;
        g = g->next;
    }

    if (total_points == 0) return;

    /* initial slot allocation */
    int remaining = SLOTS;
    g = lib->genres;
    while (g) {
        int points = g->slots;
        int seats = (int)((double)points * SLOTS / total_points);
        if (seats > remaining) seats = remaining;
        g->slots = seats;
        remaining -= seats;
        g = g->next;
    }

    /* compute remainders */
    int n = 0;
    for (g = lib->genres; g; g = g->next) n++;
    typedef struct { genre_t* g; double rem; } rem_t;
    rem_t* rems = malloc(sizeof(rem_t) * n);
    int idx = 0;
    for (g = lib->genres; g; g = g->next, idx++) {
        double exact = (double)g->slots * total_points / SLOTS;
        rems[idx].g = g;
        rems[idx].rem = exact - (int)exact;
    }

    /* sort by remainder descending */
    for (int i = 0; i < n-1; i++)
        for (int j = i+1; j < n; j++)
            if (rems[j].rem > rems[i].rem) { rem_t tmp = rems[i]; rems[i] = rems[j]; rems[j] = tmp; }

    /* distribute remaining slots */
    for (int i = 0; i < n && remaining > 0; i++, remaining--) rems[i].g->slots++;

    free(rems);

    /* fill display arrays */
    for (g = lib->genres; g; g = g->next) {
        if (g->slots > 0) {
            g->display = malloc(sizeof(book_t*) * g->slots);
            int count = 0;
            for (book_t* b = g->books; b && count < g->slots; b = b->next)
                if (b->n_reviews > 0 && !b->lost_flag) g->display[count++] = b;
            g->slots = count; /* update actual displayed books */
        }
    }
}

/* print all books of a genre */
void print_genre(library_t* lib, int gid) {
    if (!lib) return;

    genre_t* g = lib->genres;
    while (g && g->gid != gid) g = g->next;
    if (!g) { printf("IGNORED\n"); return; }

    for (book_t* b = g->books; b; b = b->next)
        printf("%d, %d\n", b->bid, b->avg);
}

/* print loans of a member */
void print_member_loans(library_t* lib, int sid) {
    if (!lib) return;

    member_t* m = lib->members;
    while (m && m->sid != sid) m = m->next;

    printf("Loans:\n");
    if (!m) return;

    for (loan_t* ln = m->loans->next; ln; ln = ln->next)
        printf("%d\n", ln->bid);
}

/* print display arrays */
void print_display(library_t* lib) {
    if (!lib) return;

    printf("Display:\n");
    int empty = 1;
    for (genre_t* g = lib->genres; g; g = g->next) {
        if (g->display && g->slots > 0) {
            empty = 0;
            printf("%d:\n", g->gid);
            for (int i = 0; i < g->slots; i++)
                if (g->display[i]) printf("%d, %d\n", g->display[i]->bid, g->display[i]->avg);
        }
    }
    if (empty) printf("(empty)\n");
}

