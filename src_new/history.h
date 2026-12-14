#ifndef HISTORY_H
#define HISTORY_H

#define MAX_SIZE 50    // maximum number of pages inside one stack
#define MAX_URL 256    // maximum length of one url

// One node in the history (Doubly Linked List)
struct Node {
    char url[MAX_URL];

    struct Node* prev;
    struct Node* next;
};

// One node in the bookmarks (another Doubly Linked List)
struct Bookmark {
    char url[MAX_URL];

    struct Bookmark* prev;
    struct Bookmark* next;
};

// The stack: an array of urls + top
struct Stack {
    char items[MAX_SIZE][MAX_URL];
    int top;
};

// Main pointers
extern struct Node* head;             // first page in the history
extern struct Node* tail;             // last page in the history
extern struct Bookmark* bookmarkHead; // first bookmark
extern struct Bookmark* bookmarkTail; // last bookmark

// ===== Stack operations =====
void stackInit(struct Stack* s);
int stackIsEmpty(struct Stack* s);
int stackIsFull(struct Stack* s);
int stackPush(struct Stack* s, const char* url);
int stackPop(struct Stack* s, char* url);
const char* stackTop(struct Stack* s);
int stackCount(struct Stack* s);
void stackDisplay(struct Stack* s);

// ===== History (Doubly Linked List) =====
void initHistory(void);
void visitPage(const char* url);
int goBack(void);
int goForward(void);
int goToHistory(int index);
int deleteHistory(const char* url);
int searchHistoryWithCS(const char* url);
int searchHistoryWithoutCS(const char* url);
void displayHistory(void);
void displayHistoryReverse(void);
void clearHistory(void);

// ===== Browser information =====
const char* getCurrentURL(void);
const char* getHistoryURL(int index);
int getHistoryCount(void);
int getBackCount(void);
const char* getBackURL(int index);
int getForwardCount(void);
const char* getForwardURL(int index);
void displayStacks(void);

// ===== Bookmarks (Doubly Linked List) =====
void initBookmarks(void);
int addBookmark(const char* url);
int deleteBookmark(const char* url);
int searchBookmarkWithCS(const char* url);
int searchBookmarkWithoutCS(const char* url);
void displayBookmarks(void);
void clearBookmarks(void);
int getBookmarkCount(void);
const char* getBookmarkURL(int index);



int  isSameTextWithCS(const char* a, const char* b);
int  isSameTextWithoutCS(const char* a, const char* b);

struct Node* findNodeWithCS(const char* url);
struct Node* findNodeWithoutCS(const char* url);
struct Bookmark* findBookmarkWithCS(const char* url);
struct Bookmark* findBookmarkWithoutCS(const char* url);

int  searchHistoryWithCS(const char* url);
int  searchHistoryWithoutCS(const char* url);
int  searchBookmarkWithCS(const char* url);
int  searchBookmarkWithoutCS(const char* url);

int  deleteHistoryAt(int index);
void displaySummary(void);

void saveStacksToFile(const char* filename);
void loadStacksFromFile(const char* filename);
void saveHistoryToFile(const char* filename);
void loadHistoryFromFile(const char* filename);
void BookmarkToFile(const char* filename);
void loadBookmarkFromFile(const char* filename);


#endif
