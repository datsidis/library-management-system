# Library Management System

A C implementation of a library management system for the HY240 Data Structures course at the University of Crete, Department of Computer Science.

---

## Project Structure


```
library-management-system/
├── phase1/                 # Basic implementation (linked lists only)
│   ├── library.h
│   ├── main.c
│   ├── Makefile
│   └── tests/
├── phase2/                 # Extended implementation (AVL trees, heap)
│   ├── library.h
│   ├── main.c
│   ├── Makefile
│   └── tests/
└── README.md
```

---

## Building and Running

### Phase 1

```
cd phase1
make
./library input.txt
```

### Phase 2

```
cd phase2
make
./library input.txt
```

---

## Commands

### Phase 1

```
S <slots> - set display slots
G <gid> "<name>" - add genre
BK <bid> <gid> "<title>" - add book
M <sid> "<name>" - add member
L <sid> <bid> - loan book
R <sid> <bid> <score|NA> <ok|lost> - return book
D - calculate display allocation
PG <gid> - print genre books
PM <sid> - print member loans
PD - print display results
```

### Phase 2 Adds

```
F "<title>" - find book by title
TOP <k> - print top k books
AM - print active members
U <bid> "<title>" - update book title
X - print system stats
BF - free all memory
```

---

## Key Features

### Phase 1

- Singly linked lists for members and loans
- Doubly linked lists for books in genres (sorted by average rating)
- O(1) loan insertion with sentinel nodes
- Local pointer updates for book repositioning (O(hops))
- Display allocation using D'Hondt method

### Phase 2

- AVL tree per genre for O(log n) title search
- Max-heap for top-k book recommendations
- Member activity tracking
- System-wide statistics

---

## Notes

- Written in C99
- Uses standard libraries only
- Academic project - Winter Semester 2025-26
