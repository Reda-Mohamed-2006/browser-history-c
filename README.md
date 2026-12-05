# Browser History Simulator (C)

A small browser simulator written in C to practise core data structures:
a fixed-size stack and two doubly linked lists.

## Features
- Visit a page, go Back and Forward like a real browser
- History: display (oldest first or newest first), search, delete, clear
- Bookmarks: add (no duplicates), search, delete, display
- Console menu (src/main.c) and an optional web UI on top of the same C core

## Data structures
| Structure | Used for | Why |
|---|---|---|
| Stack (array, MAX_SIZE 50) | Back and Forward | LIFO: the last page you opened is the first one you go back to |
| Doubly linked list (struct Node) | History | Insert at the end in O(1), walk both ways, delete a node without rescanning |
| Doubly linked list (struct Bookmark) | Bookmarks | Same idea, separate list |

When a stack is full the oldest page is dropped, so Back never runs out of memory.

## Project layout
```
src/    history.h, history.c, main.c, server.py
web/    index.html, style.css, script.js, browser.js
```

## Build and run (console)
```
gcc src/main.c src/history.c -o browser
./browser
```

## Build the shared library for the web UI
Windows:
```
gcc -shared -o history.dll src/history.c
```
Linux:
```
gcc -shared -fPIC -o libhistory.so src/history.c
```
Then run:
```
python src/server.py
```
and open the page in `web/`.

The compiled library is not committed; it is built from `history.c`.

## Author
Reda Mohamed - Computers & Control Systems Engineering, Mansoura University
