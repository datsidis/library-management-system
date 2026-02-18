#ifndef LIBRARY_H
#define LIBRARY_H

#include <stddef.h>
#include <stdio.h>    /* gia printf */
#include <stdlib.h>   /* gia malloc, free, exit */
#include <string.h>   /* gia strncpy, strcmp */
#include <math.h>     /* gia floor */

#define TITLE_MAX 128
#define NAME_MAX  64
#define REC_HEAP_CAPACITY 64

/* pagkosmios arithmos theseon provolis (apo entoli S <slots>) */
extern int SLOTS;

/* proorimes dhlwseis typedef gia na mporoume na kanoume forward references */
typedef struct book book_t;
typedef struct member member_t;
typedef struct genre genre_t;
typedef struct MemberActivity MemberActivity;
typedef struct RecHeap RecHeap;

/* LOAN: enerxos danismos
   lista ana melos me sentinel node*/
typedef struct loan {
    int sid;               /* id melous pou exei tin lista */
    int bid;               /* id vivliou pou exei daneistei */
    struct loan *next;     /* epomenos danismos tou idiou melous */
} loan_t;

/* BOOK: vivlio
   - anikei se ena genre (gid)
   - einai se diplos syndedemeni lista taxinomhmeni kata avg desc
   - borei na anikei kai sto recommendation heap (via heap_pos)*/
struct book {
    int  bid;              /* monadiko id vivliou */
    int  gid;              /* id genre sto opoio anikei */
    char title[TITLE_MAX]; /* titlos vivliou */

    /* statistika dimotikotitas */
    int sum_scores;        /* athroisma egkyrwn bathmologiwn */
    int n_reviews;         /* plithos egkyrwn bathmologiwn */
    int avg;               /* floor(sum_scores / n_reviews) i 0 an n_reviews=0 */
    int lost_flag;         /* 1 an einai dhlomeno lost */

    /* diplos syndedemeni lista tou genre taxinomhmeni kata avg desc */
    book_t *prev;
    book_t *next;

    /* thesi tou vivliou mesa sto recommendation heap, -1 an den anikei */
    int heap_pos;
};

/*BookIndex: κόμβos AVL gia anazhthsh kata titlo*/
typedef struct BookNode {
    char title[TITLE_MAX];
    book_t* book;
    struct BookNode *lc;
    struct BookNode *rc;
    int height;
} BookNode;

typedef BookNode* BookIndex;

/* MEMBER: melos vivliothikis
   - exei lista enerxwn danismwn
   - sindeetai me κόμβo MemberActivity*/
struct member {
    int  sid;               /* monadiko id melous */
    char name[NAME_MAX];    /* onoma melous */

    /*lista enerxwn danismwn me sentinel node */
    loan_t* loans;

    /*sindesi me komvo drasthriothtas */
    MemberActivity* activity;

    /*lista olwn twn melwn taxinomhmeni kata sid */
    struct member *next;
};

/*MemberActivity: drasthriothta melous krataei plithos danismwn, reviews kai athroisma bathmologiwn*/
struct MemberActivity {
    int sid;
    int loans_count;
    int reviews_count;
    int score_sum;
    struct MemberActivity* next;
};

/*RecommendationHeap: max heap me pointers se vivlia me kritirio avg kai tie-break me bid*/
struct RecHeap {
    book_t** heap;
    int size;
    int capacity;
};

/* SystemStats: genika statistika susthmatos gia tin entoli X*/
typedef struct SystemStats {
    int book_count;
    int member_count;
    int active_loans;
    long long score_sum_all;
    int score_count_all;
} SystemStats;

/*GENRE: katigoria vivliwn
   - diplos syndedemeni lista vivliwn
   - AVL bookIndex gia anazhthsh kata titlo
   - display gia apotelesmata entolis D (phase 1)
*/
struct genre {
    int  gid;
    char name[NAME_MAX];

    book_t* books;          /* diplos syndedemeni lista vivliwn sorted kata avg desc */
    int lost_count;
    int invalid_count;

    BookIndex bookIndex;    /* AVL gia titlous vivliwn */

    int slots;              /* poses theseis provolis exei auto to genre */
    book_t **display;       /* pinakas me pointers se vivlia gia provoli */

    struct genre *next;     /* lista genres taxinomhmeni kata gid */
};

/*LIBRARY: riza olou tou susthmatos*/
typedef struct library {
    genre_t  *genres;          /* kefali listas genres */
    member_t *members;         /* kefali listas melwn */

    RecHeap* recommendations;  /* recommendation heap */
    MemberActivity* activity;  /* kefali listas MemberActivity */

    SystemStats stats;         /* genika statistika susthmatos */
} library_t;


extern library_t library;

/*prototupa sunarthsewn*/


void insert_genre(library_t* lib, int gid, const char* name);
void insert_book(library_t* lib, int bid, int gid, const char* title);
void insert_member(library_t* lib, int sid, const char* name);
book_t* find_book(library_t* lib, int bid);
member_t* find_member(library_t* lib, int sid);
void loan_book(library_t* lib, int sid, int bid);
void return_book(library_t* lib, int sid, int bid, int score, const char* status);
void display_books(library_t* lib);
void print_genre(library_t* lib, int gid);
void print_member_loans(library_t* lib, int sid);
void print_display(library_t* lib);


void find_and_print_book_by_title(library_t* lib, const char* title);


void print_top_books(library_t* lib, int k);


void print_active_members(library_t* lib);


void update_book_title(library_t* lib, int bid, const char* new_title);

void print_system_stats(library_t* lib);




void free_library(library_t* lib);

#endif /* LIBRARY_H */

/*ulopoihsh se idio arxeio (main.c kanei include auto to header)*/

/*pragmatikoi orismoi twn global metavlitwn*/
int SLOTS = 0;
library_t library = { NULL, NULL, NULL, NULL, {0, 0, 0, 0, 0} };

/*voithitika gia RecHeap*/

/*dimiourgia neo heap me sygkekrimenh xoritikotita*/
static RecHeap* recheap_create(int capacity) {
    RecHeap* heap = malloc(sizeof(RecHeap));
    if (!heap) {
        perror("malloc");

        exit(1);
    }

    heap->heap = malloc(sizeof(book_t*) * capacity);
    if (!heap->heap) {

        perror("malloc");
        exit(1);
    }

    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

/*vevaiwnoume oti yparxei recommendation heap stin vivliothiki */
static void ensure_recheap(library_t* lib) {
    if (!lib->recommendations) {
        lib->recommendations = recheap_create(REC_HEAP_CAPACITY);
    }

}

/* sugkrish vivliwn gia heap: epistrefei >0 an book_a kalutero apo book_b */
static int rec_cmp(book_t* book_a, book_t* book_b) {
    if (!book_a && !book_b) return 0;

    if (!book_a) return -1;
    if (!book_b) return 1;

    if (book_a->avg > book_b->avg) return 1;
    if (book_a->avg < book_b->avg) return -1;

    if (book_a->bid < book_b->bid) return 1;
    if (book_a->bid > book_b->bid) return -1;

    return 0;
}

/* allagh theseon duo stoixeiwn sto heap */
static void heap_swap(book_t** first, book_t** second) {
    book_t* temp = *first;
    *first = *second;
    *second = temp;
}

/* metafora vivliou pros ta panw sto heap an xreiazetai */
static void heapify_up(RecHeap* heap, int index) {
    while (index > 0) {
        int parent_index = (index - 1) / 2;

        if (rec_cmp(heap->heap[index], heap->heap[parent_index]) > 0) {
            book_t* book_child = heap->heap[index];
            book_t* book_parent = heap->heap[parent_index];



            int temp_pos = book_child->heap_pos;
            book_child->heap_pos = book_parent->heap_pos;
            book_parent->heap_pos = temp_pos;

            heap_swap(&heap->heap[index], &heap->heap[parent_index]);
            index = parent_index;
        } else {
            break;
        }
    }
}

/* metafora vivliou pros ta katw sto heap an xreiazetai */
static void heapify_down(RecHeap* heap, int index) {
    int size = heap->size;

    while (1) {
        int left_child = 2 * index + 1;
        int right_child = 2 * index + 2;
        int largest = index;

        if (left_child < size &&
            rec_cmp(heap->heap[left_child], heap->heap[largest]) > 0) {
            largest = left_child;
        }

        if (right_child < size &&
            rec_cmp(heap->heap[right_child], heap->heap[largest]) > 0) {
            largest = right_child;
        }

        if (largest != index) {
            book_t* book_i = heap->heap[index];
            book_t* book_j = heap->heap[largest];

            int temp_pos = book_i->heap_pos;
            book_i->heap_pos = book_j->heap_pos;
            book_j->heap_pos = temp_pos;

            heap_swap(&heap->heap[index], &heap->heap[largest]);
            index = largest;
        } else {
            break;
        }
    }
}

/* afairesi vivliou apo to heap me vasi to heap_pos */
static void recheap_remove_book(RecHeap* heap, book_t* book) {
    if (!heap || !book) return;

    int position = book->heap_pos;
    if (position < 0 || position >= heap->size) return;


    int last_index = heap->size - 1;

    if (position != last_index) {
        heap->heap[position] = heap->heap[last_index];
        heap->heap[position]->heap_pos = position;
    }

    heap->size--;
    book->heap_pos = -1;

    if (position < heap->size) {
        heapify_up(heap, position);
        heapify_down(heap, position);
    }
}

/* isagogi vivliou sto heap me periorismo capacity */
static void recheap_insert_book(RecHeap* heap, book_t* book) {
    if (!heap || !book) return;
    if (book->lost_flag || book->n_reviews == 0) return;


    /* an einai idi mesa, apla ksanataxinomoume */
    if (book->heap_pos != -1) {
        heapify_up(heap, book->heap_pos);
        heapify_down(heap, book->heap_pos);
        return;
    }

    /* xwraei akoma sto heap */
    if (heap->size < heap->capacity) {
        int index = heap->size++;
        heap->heap[index] = book;
        book->heap_pos = index;
        heapify_up(heap, index);
    } else {

        /* vres to xeirotero vivlio sto heap gia na dei an prepei na to antikatastisei */
        int worst_index = 0;
        for (int i = 1; i < heap->size; i++) {

            if (rec_cmp(heap->heap[i], heap->heap[worst_index]) < 0) {
                worst_index = i;
            }
        }

        /* an to neo vivlio einai kalytero, antikathistoume */
        if (rec_cmp(book, heap->heap[worst_index]) > 0) {
            heap->heap[worst_index]->heap_pos = -1;
            heap->heap[worst_index] = book;
            book->heap_pos = worst_index;

            heapify_up(heap, worst_index);
            heapify_down(heap, worst_index);
        }
    }
}

/*klhsh otan allazei to avg enos vivliou*/
static void update_recommendations_on_score_change(library_t* lib, book_t* book) {
    if (!book) return;

    ensure_recheap(lib);
    RecHeap* heap = lib->recommendations;

    if (book->lost_flag || book->n_reviews == 0) {
        recheap_remove_book(heap, book);
        return;
    }

    if (book->heap_pos == -1) {
        recheap_insert_book(heap, book);
    } else {
        heapify_up(heap, book->heap_pos);
        heapify_down(heap, book->heap_pos);
    }
}



/*member helpers*/

/* dimiourgia neou komvou drasthriothtas gia melos */
static MemberActivity* create_activity_for_member(library_t* lib, int sid) {
    MemberActivity* activity_node = malloc(sizeof(MemberActivity));
    if (!activity_node) {
        perror("malloc");
        exit(1);
    }

    activity_node->sid = sid;
    activity_node->loans_count = 0;
    activity_node->reviews_count = 0;
    activity_node->score_sum = 0;

    /* eisagwgh sthn arxh tis listas activity */
    activity_node->next = lib->activity;
    lib->activity = activity_node;

    return activity_node;
}

/*book index helpers avl*/

/*ypsos komvou AVL*/
static int avl_height(BookNode* node) {
    return node ? node->height : 0;
}

/*megisto apo duo akeraious*/
static int avl_max_int(int a, int b) {
    return (a > b) ? a : b;
}

/*enhmerosi ypsous komvou*/
static void avl_update_height(BookNode* node) {
    if (!node) return;
    node->height = 1 + avl_max_int(avl_height(node->lc), avl_height(node->rc));
}

/*ypologismos diaforas ypsous aristerou-deksiou paidiou*/
static int avl_balance(BookNode* node) {

    return node ? avl_height(node->lc) - avl_height(node->rc) : 0;
}

/* deksia peristrofh (right rotation) */
static BookNode* avl_right_rotate(BookNode* node_y) {
    BookNode* node_x = node_y->lc;
    BookNode* node_t2 = node_x->rc;

    node_x->rc = node_y;
    node_y->lc = node_t2;

    avl_update_height(node_y);
    avl_update_height(node_x);
    return node_x;
}

/* aristeri peristrofh (left rotation) */
static BookNode* avl_left_rotate(BookNode* node_x) {
    BookNode* node_y = node_x->rc;
    BookNode* node_t2 = node_y->lc;

    node_y->lc = node_x;
    node_x->rc = node_t2;

    avl_update_height(node_x);
    avl_update_height(node_y);
    return node_y;
}

/* dimiourgia komvou AVL */
static BookNode* avl_new_node(const char* title, book_t* book) {
    BookNode* node = malloc(sizeof(BookNode));
    if (!node) {
        perror("malloc");
        exit(1);
    }

    strncpy(node->title, title, TITLE_MAX - 1);
    node->title[TITLE_MAX - 1] = '\0';
    node->book = book;
    node->lc = NULL;
    node->rc = NULL;
    node->height = 1;
    return node;
}

/* eisagwgi vivliou sto AVL me vasi ton titlo*/
static BookNode* avl_insert(BookNode* root, const char* title, book_t* book) {
    if (!root) {
        return avl_new_node(title, book);
    }

    int cmp = strcmp(title, root->title);
    if (cmp < 0) {
        root->lc = avl_insert(root->lc, title, book);
    } else if (cmp > 0) {
        root->rc = avl_insert(root->rc, title, book);

    } else {
        /* unique titles: an yparxei idi, enhmerwnoume mono to pointer sto book */
        root->book = book;
        return root;
    }


    avl_update_height(root);
    int balance = avl_balance(root);

    /* LL periptosi */
    if (balance > 1 && strcmp(title, root->lc->title) < 0) {

        return avl_right_rotate(root);
    }

    /* RR periptosi */
    if (balance < -1 && strcmp(title, root->rc->title) > 0) {
        return avl_left_rotate(root);
    }

    /* LR periptosi */
    if (balance > 1 && strcmp(title, root->lc->title) > 0) {
        root->lc = avl_left_rotate(root->lc);
        return avl_right_rotate(root);

    }

    /* RL periptosi */
    if (balance < -1 && strcmp(title, root->rc->title) < 0) {
        root->rc = avl_right_rotate(root->rc);
        return avl_left_rotate(root);
    }

    return root;
}

/*vres ton komvo me ton mikrotero titlo (lexicographically) */
static BookNode* avl_min_value_node(BookNode* node) {
    BookNode* current = node;
    while (current && current->lc) {
        current = current->lc;

    }
    return current;
}

/*diagrafi komvou apo to AVL me vasi titlo */
static BookNode* avl_delete(BookNode* root, const char* title) {
    if (!root) return NULL;

    int cmp = strcmp(title, root->title);

    if (cmp < 0) {
        root->lc = avl_delete(root->lc, title);
    } else if (cmp > 0) {
        root->rc = avl_delete(root->rc, title);
    } else {
        /*vrikame ton komvo gia diagrafi */
        if (!root->lc || !root->rc) {
            BookNode* temp = root->lc ? root->lc : root->rc;

            if (!temp) {
                temp = root;
                root = NULL;
            } else {
                *root = *temp;
            }
            free(temp);
        } else {
            BookNode* temp = avl_min_value_node(root->rc);
            strncpy(root->title, temp->title, TITLE_MAX);
            root->book = temp->book;
            root->rc = avl_delete(root->rc, temp->title);
        }
    }

    if (!root) return NULL;

    avl_update_height(root);
    int balance = avl_balance(root);

    if (balance > 1 && avl_balance(root->lc) >= 0) {
        return avl_right_rotate(root);
    }

    if (balance > 1 && avl_balance(root->lc) < 0) {
        root->lc = avl_left_rotate(root->lc);
        return avl_right_rotate(root);
    }

    if (balance < -1 && avl_balance(root->rc) <= 0) {
        return avl_left_rotate(root);
    }

    if (balance < -1 && avl_balance(root->rc) > 0) {
        root->rc = avl_right_rotate(root->rc);
        return avl_left_rotate(root);
    }

    return root;
}

/*anazhthsh sto AVL me vasi titlo */
static BookNode* avl_search(BookNode* root, const char* title) {
    if (!root) return NULL;

    int cmp = strcmp(title, root->title);
    if (cmp == 0) return root;
    if (cmp < 0) return avl_search(root->lc, title);
    return avl_search(root->rc, title);
}

/*anadromiko free olwn twn komvwn tou AVL */
static void avl_free(BookNode* root) {
    if (!root) return;
    avl_free(root->lc);
    avl_free(root->rc);
    free(root);
}



/*isagogi neou genre taxinomhmenou kata gid */
void insert_genre(library_t* lib, int gid, const char* name) {
    if (!lib) return;

    genre_t* prev_genre = NULL;
    genre_t* current_genre = lib->genres;

    while (current_genre && current_genre->gid < gid) {
        prev_genre = current_genre;
        current_genre = current_genre->next;
    }

    if (current_genre && current_genre->gid == gid) {
        /*idi yparxei */
        return;
    }

    genre_t* new_genre = malloc(sizeof(genre_t));
    if (!new_genre) {
        perror("malloc");
        exit(1);
    }

    new_genre->gid = gid;
    strncpy(new_genre->name, name, NAME_MAX - 1);
    new_genre->name[NAME_MAX - 1] = '\0';

    new_genre->books = NULL;
    new_genre->lost_count = 0;
    new_genre->invalid_count = 0;
    new_genre->bookIndex = NULL;
    new_genre->slots = 0;
    new_genre->display = NULL;

    new_genre->next = current_genre;

    if (prev_genre) {
        prev_genre->next = new_genre;
    } else {
        lib->genres = new_genre;
    }
}

/* isagogi neou vivliou sto genre tou, taxinomhmeno kata avg desc */
void insert_book(library_t* lib, int bid, int gid, const char* title) {
    if (!lib) return;

    genre_t* genre = lib->genres;
    while (genre && genre->gid != gid) {
        genre = genre->next;
    }
    if (!genre) return;

    book_t* current_book = genre->books;
    while (current_book) {
        if (current_book->bid == bid) {
            /* idi yparxei */
            return;
        }
        current_book = current_book->next;
    }

    book_t* new_book = malloc(sizeof(book_t));
    if (!new_book) {
        perror("malloc");
        exit(1);
    }

    new_book->bid = bid;
    new_book->gid = gid;
    strncpy(new_book->title, title, TITLE_MAX - 1);
    new_book->title[TITLE_MAX - 1] = '\0';

    new_book->sum_scores = 0;
    new_book->n_reviews = 0;
    new_book->avg = 0;
    new_book->lost_flag = 0;
    new_book->prev = NULL;
    new_book->next = NULL;
    new_book->heap_pos = -1;

    /* isagogi sti lista vivliwn tou genre se seira avg desc */
    book_t* prev_book = NULL;
    current_book = genre->books;
    while (current_book && current_book->avg >= new_book->avg) {
        prev_book = current_book;
        current_book = current_book->next;
    }

    new_book->next = current_book;
    new_book->prev = prev_book;

    if (current_book) {
        current_book->prev = new_book;
    }

    if (prev_book) {
        prev_book->next = new_book;
    } else {
        genre->books = new_book;
    }

    /* enhmerwsi statistikon */
    lib->stats.book_count++;

    /* isagogi sto AVL titlwn tou genre */
    genre->bookIndex = avl_insert(genre->bookIndex, new_book->title, new_book);
}

/* isagogi neou melous me taxinomisi kata sid kai dimiourgia sentinel loan + activity */
void insert_member(library_t* lib, int sid, const char* name) {
    if (!lib) return;

    member_t* prev_member = NULL;
    member_t* current_member = lib->members;

    while (current_member && current_member->sid < sid) {
        prev_member = current_member;
        current_member = current_member->next;
    }

    if (current_member && current_member->sid == sid) {
        /* idi yparxei */
        return;
    }

    member_t* new_member = malloc(sizeof(member_t));
    if (!new_member) {
        perror("malloc");
        exit(1);
    }

    new_member->sid = sid;
    strncpy(new_member->name, name, NAME_MAX - 1);
    new_member->name[NAME_MAX - 1] = '\0';

    /* dimiourgia sentinel loan node */
    new_member->loans = malloc(sizeof(loan_t));
    if (!new_member->loans) {
        perror("malloc");
        exit(1);
    }
    new_member->loans->sid = sid;
    new_member->loans->bid = -1;
    new_member->loans->next = NULL;

    /* dimiourgia komvou drasthriothtas */
    new_member->activity = create_activity_for_member(lib, sid);

    new_member->next = current_member;
    if (prev_member) {
        prev_member->next = new_member;
    } else {
        lib->members = new_member;
    }

    lib->stats.member_count++;
}

/* anazhthsh vivliou me vasi bid se ola ta genres */
book_t* find_book(library_t* lib, int bid) {
    genre_t* genre = lib->genres;
    while (genre) {
        book_t* book = genre->books;
        while (book) {
            if (book->bid == bid) {
                return book;
            }
            book = book->next;
        }
        genre = genre->next;
    }
    return NULL;
}

/* anazhthsh melous me vasi sid */
member_t* find_member(library_t* lib, int sid) {
    member_t* member = lib->members;
    while (member) {
        if (member->sid == sid) {
            return member;
        }
        member = member->next;
    }
    return NULL;
}

/* anazhthsh danismou gia sygkekrimeno vivlio se ena melos */
static loan_t* find_loan(member_t* member, int bid, loan_t** prev_out) {
    loan_t* prev_loan = member->loans;       /* sentinel */
    loan_t* current_loan = member->loans->next;

    while (current_loan) {
        if (current_loan->bid == bid) {
            if (prev_out) {
                *prev_out = prev_loan;
            }
            return current_loan;
        }
        prev_loan = current_loan;
        current_loan = current_loan->next;
    }
    return NULL;
}

/* dimiourgia neou danismou gia melos an den uparxei idi */
void loan_book(library_t* lib, int sid, int bid) {
    if (!lib) return;

    member_t* member = find_member(lib, sid);
    if (!member) return;

    book_t* book = find_book(lib, bid);
    if (!book) return;

    /* elegxos an to vivlio einai idi daneismeno apo auto to melos */
    loan_t* current_loan = member->loans->next;
    while (current_loan) {
        if (current_loan->bid == bid) {
            return;
        }
        current_loan = current_loan->next;
    }

    /* prosthiki sto telos gia FIFO logiki */
    loan_t* new_loan = malloc(sizeof(loan_t));
    if (!new_loan) {
        perror("malloc");
        exit(1);
    }

    new_loan->sid = sid;
    new_loan->bid = bid;
    new_loan->next = NULL;

    loan_t* last_loan = member->loans;
    while (last_loan->next) {
        last_loan = last_loan->next;
    }
    last_loan->next = new_loan;

    /* enhmerwsi drasthriothtas kai stats */
    if (member->activity) {
        member->activity->loans_count++;
    }
    lib->stats.active_loans++;
}

/* anadiataxi vivliou se lista genre meta apo allagi avg */
static void reposition_book(book_t* book, genre_t* genre) {
    if (!book || !genre) return;

    /* afairesi apo thn trexousa thesi */
    if (book->prev) {
        book->prev->next = book->next;
    } else {
        genre->books = book->next;
    }

    if (book->next) {
        book->next->prev = book->prev;
    }

    book_t* prev_book = NULL;
    book_t* current_book = genre->books;

    while (current_book && current_book->avg >= book->avg) {
        prev_book = current_book;
        current_book = current_book->next;
    }

    /*isagogi stin nea thesi */
    book->prev = prev_book;
    book->next = current_book;

    if (current_book) {
        current_book->prev = book;
    }

    if (prev_book) {
        prev_book->next = book;
    } else {
        genre->books = book;
    }
}

/* epistrofi vivliou, me enallaktika status kai score */
/* score == -1 shmainei NA */
void return_book(library_t* lib, int sid, int bid, int score, const char* status) {
    if (!lib) return;

    member_t* member = find_member(lib, sid);
    if (!member) return;

    loan_t* prev_loan = NULL;
    loan_t* loan = find_loan(member, bid, &prev_loan);
    if (!loan) return;

    book_t* book = find_book(lib, bid);
    genre_t* genre = lib->genres;
    while (genre && book && genre->gid != book->gid) {
        genre = genre->next;
    }

    /* periptwsi lost */
    if (strcmp(status, "lost") == 0) {
        if (book) {
            book->lost_flag = 1;
            if (lib->recommendations) {
                recheap_remove_book(lib->recommendations, book);
            }
        }

        if (genre) {
            genre->lost_count++;
        }


        prev_loan->next = loan->next;
        free(loan);
        lib->stats.active_loans--;
        return;
    }

    /* periptwsi ok me NA (xwris bathmologia) */
    if (strcmp(status, "ok") == 0 && score == -1) {
        prev_loan->next = loan->next;
        free(loan);
        lib->stats.active_loans--;

        return;
    }

    /* periptwsi ok me invalid score */
    if (strcmp(status, "ok") == 0 && (score < 0 || score > 10)) {
        if (genre) {
            genre->invalid_count++;
        }
        prev_loan->next = loan->next;
        free(loan);
        lib->stats.active_loans--;

        return;
    }

    /* periptwsi ok me egkyri bathmologia */
    if (strcmp(status, "ok") == 0) {
        if (book) {
            book->n_reviews++;
            book->sum_scores += score;

            if (book->n_reviews > 0) {
                book->avg = (int)floor((double)book->sum_scores / book->n_reviews);
            } else {
                book->avg = 0;
            }

            if (genre) {
                reposition_book(book, genre);
            }

            update_recommendations_on_score_change(lib, book);
        }

        if (member->activity) {
            member->activity->reviews_count++;
            member->activity->score_sum += score;
        }

        lib->stats.score_sum_all += score;
        lib->stats.score_count_all++;

        prev_loan->next = loan->next;
        free(loan);
        lib->stats.active_loans--;
        return;
    }

    /* agnwsto status, apla svhnoume ton danismo */
    prev_loan->next = loan->next;
    free(loan);
    lib->stats.active_loans--;
}

/* katharismos tou display enos genre */
static void clear_display(genre_t* genre) {
    if (!genre) return;

    if (genre->display) {
        free(genre->display);
    }

    genre->display = NULL;
    genre->slots = 0;
}

/*ylopoihsh entolis D: ypologismos display gia kathe genre */
void display_books(library_t* lib) {
    if (!lib || SLOTS <= 0) return;

    genre_t* genre = lib->genres;

    /*katharizoume prohgoumeno display */
    while (genre) {
        clear_display(genre);
        genre = genre->next;
    }

    /* ypologismos points gia kathe genre */
    int total_points = 0;
    genre = lib->genres;

    while (genre) {
        int genre_points = 0;

        for (book_t* book = genre->books; book; book = book->next) {
            if (book->n_reviews > 0 && !book->lost_flag) {
                genre_points += book->sum_scores;
            }
        }

        genre->slots = genre_points; /*proswrina apothikeuoume ta points sto slots */
        total_points += genre_points;

        genre = genre->next;
    }

    if (total_points == 0) {
        return;
    }

    /*arxiki katonomi thesiwn provolis sta genres */
    int remaining_slots = SLOTS;
    genre = lib->genres;

    while (genre) {
        int genre_points = genre->slots;
        int seats_for_genre = (int)((double)genre_points * SLOTS / total_points);

        if (seats_for_genre > remaining_slots) {
            seats_for_genre = remaining_slots;
        }

        genre->slots = seats_for_genre;
        remaining_slots -= seats_for_genre;


        genre = genre->next;
    }

    /*ypologismos remainders gia enwsi megaluterwn ypoloipwn */
    int genre_count = 0;
    for (genre = lib->genres; genre; genre = genre->next) {
        genre_count++;
    }

    typedef struct {
        genre_t* genre;
        double remainder;
    } remainder_entry;


    remainder_entry* remainders = malloc(sizeof(remainder_entry) * genre_count);
    if (!remainders) {
        perror("malloc");
        exit(1);
    }

    int index = 0;
    for (genre = lib->genres; genre; genre = genre->next, index++) {
        double exact = (double)genre->slots * total_points / SLOTS;
        remainders[index].genre = genre;
        remainders[index].remainder = exact - (int)exact;
    }

    /* bubblesort kata fthinousa seira remainder */
    for (int i = 0; i < genre_count - 1; i++) {
        for (int j = i + 1; j < genre_count; j++) {
            if (remainders[j].remainder > remainders[i].remainder) {
                remainder_entry temp = remainders[i];
                remainders[i] = remainders[j];
                remainders[j] = temp;
            }
        }
    }

    /* moirazoume ta upoloipa slots me vasi ta megalutera remainders */
    for (int i = 0; i < genre_count && remaining_slots > 0; i++, remaining_slots--) {
        remainders[i].genre->slots++;
    }

    free(remainders);

    /* gemizoume to display me ta kalytera vivlia kathe genre */
    for (genre = lib->genres; genre; genre = genre->next) {
        if (genre->slots > 0) {
            genre->display = malloc(sizeof(book_t*) * genre->slots);
            if (!genre->display) {
                perror("malloc");
                exit(1);
            }

            int count = 0;
            for (book_t* book = genre->books; book && count < genre->slots; book = book->next) {
                if (book->n_reviews > 0 && !book->lost_flag) {
                    genre->display[count++] = book;
                }
            }

            genre->slots = count;
        }
    }
}

/* ektypwsi vivliwn enos genre (debug: PG) */
void print_genre(library_t* lib, int gid) {
    if (!lib) return;

    genre_t* genre = lib->genres;
    while (genre && genre->gid != gid) {
        genre = genre->next;
    }

    if (!genre) {
        printf("IGNORED\n");
        return;
    }

    for (book_t* book = genre->books; book; book = book->next) {
        printf("%d, %d\n", book->bid, book->avg);
    }
}

/* ektypwsi danismwn enos melous (PM) */
void print_member_loans(library_t* lib, int sid) {
    if (!lib) return;

    member_t* member = find_member(lib, sid);

    printf("Loans:\n");
    if (!member) return;

    for (loan_t* loan = member->loans->next; loan; loan = loan->next) {
        printf("%d\n", loan->bid);
    }
}

/* ektypwsi apotelesmatwn Display (PD) */
void print_display(library_t* lib) {
    if (!lib) return;

    printf("Display:\n");
    int empty = 1;

    for (genre_t* genre = lib->genres; genre; genre = genre->next) {
        if (genre->display && genre->slots > 0) {
            empty = 0;
            printf("%d:\n", genre->gid);

            for (int i = 0; i < genre->slots; i++) {
                if (genre->display[i]) {
                    printf("%d, %d\n",
                           genre->display[i]->bid,
                           genre->display[i]->avg);
                }
            }
        }
    }

    if (empty) {
        printf("(empty)\n");
    }
}



/* F <title>: anazhthsh vivliou me vasi titlo sto BookIndex olwn twn genres */
void find_and_print_book_by_title(library_t* lib, const char* title) {
    if (!lib || !title) return;

    genre_t* genre = lib->genres;
    while (genre) {
        BookNode* node = avl_search(genre->bookIndex, title);
        if (node && node->book) {
            book_t* book = node->book;
            printf("Book %d \"%s\" avg=%d\n",
                   book->bid, book->title, book->avg);
            return;
        }
        genre = genre->next;
    }


    printf("NOT FOUND\n");
}

/*TOP <k>: ektypwsi twn k kalyterwn vivliwn apo to recommendation heap*/
void print_top_books(library_t* lib, int k) {
    printf("Top Books:\n");

    if (!lib || !lib->recommendations || lib->recommendations->size == 0 || k <= 0) {
        return;
    }

    RecHeap* heap = lib->recommendations;
    int count = heap->size;
    if (k > count) {
        k = count;
    }

    /*antigrafoume ta vivlia se prosorino pinaka kai ta taxinomoume */
    book_t** temp_array = malloc(sizeof(book_t*) * count);
    if (!temp_array) {
        perror("malloc");
        exit(1);
    }

    for (int i = 0; i < count; i++) {
        temp_array[i] = heap->heap[i];
    }

    /* bubble sort kata rec_cmp desc */
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {

            if (rec_cmp(temp_array[j], temp_array[i]) > 0) {
                book_t* temp_book = temp_array[i];
                temp_array[i] = temp_array[j];
                temp_array[j] = temp_book;
            }
        }
    }

    for (int i = 0; i < k; i++) {
        book_t* book = temp_array[i];
        printf("%d \"%s\" avg=%d\n",
               book->bid, book->title, book->avg);
    }

    free(temp_array);
}

/*AM: ektypwsi energwn melwn (osoi exoun loans + reviews > 0) */
void print_active_members(library_t* lib) {
    if (!lib) return;

    int found_active = 0;
    MemberActivity* activity_node = lib->activity;

    /* elegxoume an yparxei esto ena energo melos */
    while (activity_node) {
        int total_actions = activity_node->loans_count +
                            activity_node->reviews_count;
        if (total_actions > 0) {
            found_active = 1;
            break;
        }
        activity_node = activity_node->next;
    }

    if (!found_active) {
        printf("NO ACTIVE MEMBERS\n");
        return;
    }

    printf("Active Members:\n");
    activity_node = lib->activity;

    while (activity_node) {
        int total_actions = activity_node->loans_count +
                            activity_node->reviews_count;

        if (total_actions > 0) {
            member_t* member = find_member(lib, activity_node->sid);
            const char* member_name = member ? member->name : "";

            printf("%d %s loans=%d reviews=%d\n",
                   activity_node->sid,
                   member_name,
                   activity_node->loans_count,
                   activity_node->reviews_count);
        }

        activity_node = activity_node->next;
    }
}

/* U <bid> "<new_title>": allagh titlou vivliou kai enhmerwsi BookIndex */
void update_book_title(library_t* lib, int bid, const char* new_title) {
    if (!lib || !new_title) return;

    book_t* book = find_book(lib, bid);
    if (!book) {
        printf("IGNORED\n");
        return;
    }

    genre_t* genre = lib->genres;
    while (genre && genre->gid != book->gid) {
        genre = genre->next;
    }

    if (genre && genre->bookIndex) {
        genre->bookIndex = avl_delete(genre->bookIndex, book->title);
    }

    strncpy(book->title, new_title, TITLE_MAX - 1);
    book->title[TITLE_MAX - 1] = '\0';

    if (genre) {
        genre->bookIndex = avl_insert(genre->bookIndex, book->title, book);
    }

    printf("DONE\n");
}

/* X: ektypwsi synoptikwn statistikon systhmatos */
void print_system_stats(library_t* lib) {
    if (!lib) return;

    int books = lib->stats.book_count;
    int members = lib->stats.member_count;
    int active_loans = lib->stats.active_loans;

    double global_avg = 0.0;
    if (lib->stats.score_count_all > 0) {
        global_avg = (double)lib->stats.score_sum_all /
                     lib->stats.score_count_all;
    }

    printf("Stats: books=%d members=%d loans=%d avg=%.2f\n",
           books, members, active_loans, global_avg);
}

/* BF: apodesmeusi mnimis olwn twn domwn kai reset stats */
void free_library(library_t* lib) {
    if (!lib) return;

    /* genres, vivlia, display, AVL */
    genre_t* genre = lib->genres;
    while (genre) {
        genre_t* next_genre = genre->next;

        if (genre->display) {
            free(genre->display);
        }

        book_t* book = genre->books;
        while (book) {
            book_t* next_book = book->next;
            free(book);
            book = next_book;
        }

        avl_free(genre->bookIndex);
        free(genre);

        genre = next_genre;
    }
    lib->genres = NULL;

    /* members kai loans */
    member_t* member = lib->members;
    while (member) {
        member_t* next_member = member->next;

        loan_t* loan = member->loans;
        while (loan) {
            loan_t* next_loan = loan->next;
            free(loan);
            loan = next_loan;
        }

        free(member);
        member = next_member;
    }
    lib->members = NULL;

    /* lista MemberActivity */
    MemberActivity* activity_node = lib->activity;
    while (activity_node) {
        MemberActivity* next_activity = activity_node->next;
        free(activity_node);
        activity_node = next_activity;

    }
    lib->activity = NULL;

    /* free recommendation heap */
    if (lib->recommendations) {
        if (lib->recommendations->heap) {
            free(lib->recommendations->heap);
            
        }
        free(lib->recommendations);
        lib->recommendations = NULL;
    }

    /* reset stats kai SLOTS */
    lib->stats.book_count = 0;
    lib->stats.member_count = 0;
    lib->stats.active_loans = 0;
    lib->stats.score_sum_all = 0;
    lib->stats.score_count_all = 0;
    SLOTS = 0;
}
