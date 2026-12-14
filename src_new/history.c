#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "history.h"

// ===== Global variables =====

struct Node* head = NULL;
struct Node* tail = NULL;

struct Bookmark* bookmarkHead = NULL;
struct Bookmark* bookmarkTail = NULL;

struct Stack backStack;      // the pages we can go back to
struct Stack forwardStack;   // the pages we can go forward to

char currentPage[MAX_URL] = "";   // the page opened now

// ===== Small helpers  =====

// Copy one text inside another
void copyText(char* dest, const char* src) {
    int i;

    for (i = 0; src[i] != '\0' && i < MAX_URL - 1; i++)
        dest[i] = src[i];

    dest[i] = '\0';
}

// Compare two texts: 1 if they are the same, 0 if not
int isSameTextWithCS(const char* a, const char* b) {
    int i = 0;

    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i])
            return 0;
        i++;
    }

    if (a[i] == b[i])   // both texts finished together
        return 1;

    return 0;
}

int isSameTextWithoutCS(const char* a, const char* b) {
    int i = 0;

    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
        i++;
    }

    return a[i] == b[i];
}

// ===== Stack functions =====

// Make the stack empty
void stackInit(struct Stack* s) {
    s->top = -1;
}

// 1 if the stack has no element
int stackIsEmpty(struct Stack* s) {
    if (s->top == -1)
        return 1;

    return 0;
}

// 1 if the stack is full
int stackIsFull(struct Stack* s) {
    if (s->top == MAX_SIZE - 1)
        return 1;

    return 0;
}

// Add a url on the top of the stack
int stackPush(struct Stack* s, const char* url) {
    if (stackIsFull(s))
        return 0;

    s->top = s->top + 1;
    copyText(s->items[s->top], url);

    return 1;
}

// Remove the top url and copy it inside url
int stackPop(struct Stack* s, char* url) {
    if (stackIsEmpty(s))
        return 0;

    copyText(url, s->items[s->top]);
    s->top = s->top - 1;

    return 1;
}

// Look at the top url without removing it
const char* stackTop(struct Stack* s) {
    if (stackIsEmpty(s))
        return "";

    return s->items[s->top];
}

// Number of urls inside the stack
int stackCount(struct Stack* s) {
    return s->top + 1;
}

// Print the stack from top to bottom
void stackDisplay(struct Stack* s) {
    int i;

    if (stackIsEmpty(s)) {
        printf("(empty)\n");
        return;
    }

    for (i = s->top; i >= 0; i--)
        printf("%d. %s\n", s->top - i + 1, s->items[i]);
}

// Add a page to a stack, and if the stack is full remove the oldest page
void saveInStack(struct Stack* s, const char* url) {
    int i;

    if (stackIsFull(s)) {
        printf("Stack is Full: the oldest page was removed\n");

        for (i = 0; i < MAX_SIZE - 1; i++)
            copyText(s->items[i], s->items[i + 1]);

        s->top = MAX_SIZE - 2;
    }

    stackPush(s, url);
}

// ===== History functions (Doubly Linked List) =====

// Create a new node and copy the url inside it
struct Node* createNode(const char* url) {
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));

    if (newNode == NULL) {
        printf("Memory allocation failed\n");
        return NULL;
    }

    copyText(newNode->url, url);
    newNode->prev = NULL;
    newNode->next = NULL;

    return newNode;
}

// Add a new page at the end of the history
void addHistory(const char* url) {
    struct Node* newNode = createNode(url);

    if (newNode == NULL)
        return;

    if (head == NULL) {       // first page
        head = newNode;
        tail = newNode;
    }
    else {                    // add after the last node
        tail->next = newNode;
        newNode->prev = tail;
        tail = newNode;
    }
}

// Get a node by its index (0 = oldest page)
struct Node* getNode(int index) {
    int i = 0;
    struct Node* temp = head;

    if (index < 0)
        return NULL;

    while (temp != NULL && i < index) {
        temp = temp->next;
        i++;
    }

    return temp;
}

// Search a url inside the history and return its node, or NULL
struct Node* findNodeWithCS(const char* url) {
    struct Node* temp = head;

    while (temp != NULL) {
        if (isSameTextWithCS(temp->url, url))
            return temp;

        temp = temp->next;
    }

    return NULL;
}

struct Node* findNodeWithoutCS(const char* url) {
    struct Node* temp = head;

    while (temp != NULL) {
        if (isSameTextWithoutCS(temp->url, url))
            return temp;

        temp = temp->next;
    }

    return NULL;
}

// Delete a page from the history by its url
int deleteHistory(const char* url) {
    struct Node* node = findNodeWithCS(url);

    if (node == NULL) {
        printf("Website not found in History\n");
        return 0;
    }

    // First node
    if (node->prev == NULL)
        head = node->next;
    else
        node->prev->next = node->next;

    // Last node
    if (node->next == NULL)
        tail = node->prev;
    else
        node->next->prev = node->prev;

    free(node);

    return 1;
}

// Delete a page from the history by its index (0 = oldest page)
int deleteHistoryAt(int index) {
    struct Node* node = getNode(index);

    if (node == NULL) {
        printf("Invalid number\n");
        return 0;
    }

    if (node->prev == NULL)
        head = node->next;
    else
        node->prev->next = node->next;

    if (node->next == NULL)
        tail = node->prev;
    else
        node->next->prev = node->prev;

    free(node);
    return 1;
}

// Search a page in the history
int searchHistoryWithCS(const char* url) {
    struct Node* node = findNodeWithCS(url);

    if (node == NULL) {
        printf("Website not found in History\n");
        return 0;
    }

    printf("Found in History: %s\n", node->url);

    return 1;
}

int searchHistoryWithoutCS(const char* url) {
    struct Node* node = findNodeWithoutCS(url);

    if (node == NULL) {
        printf("Website not found in History\n");
        return 0;
    }

    printf("Found in History: %s\n", node->url);

    return 1;
}

// Print the history from the oldest page to the newest one
void displayHistory(void) {
    int number = 1;
    struct Node* temp = head;

    if (head == NULL) {
        printf("History is empty\n");
        return;
    }

    printf("\n===== Browser History =====\n");

    while (temp != NULL) {
        printf("%d. %s", number, temp->url);

        if (isSameTextWithCS(temp->url, currentPage))
            printf("   <-- Current Page");

        printf("\n");

        temp = temp->next;
        number++;
    }
}

// Print the history from the newest page to the oldest one
void displayHistoryReverse(void) {
    int number = getHistoryCount();
    struct Node* temp = tail;

    if (tail == NULL) {
        printf("History is empty\n");
        return;
    }

    printf("\n===== Browser History (reverse) =====\n");

    while (temp != NULL) {
        printf("%d. %s", number, temp->url);

        if (isSameTextWithCS(temp->url, currentPage))
            printf("   <-- Current Page");

        printf("\n");

        temp = temp->prev;
        number--;
    }
}

// Count the pages in the history
int getHistoryCount(void) {
    int count = 0;
    struct Node* temp = head;

    while (temp != NULL) {
        count++;
        temp = temp->next;
    }

    return count;
}

// Get a url by its index
const char* getHistoryURL(int index) {
    struct Node* node = getNode(index);

    if (node == NULL)
        return "";

    return node->url;
}

// Delete all the pages and free the memory
void clearHistory(void) {
    struct Node* temp = head;
    struct Node* nextNode;

    while (temp != NULL) {
        nextNode = temp->next;
        free(temp);
        temp = nextNode;
    }

    head = NULL;
    tail = NULL;
}

// ===== Browser operations =====

// Start again from zero: empty history, empty stacks, no current page
void initHistory(void) {
    clearHistory();
    stackInit(&backStack);
    stackInit(&forwardStack);
    currentPage[0] = '\0';
}

// Open a new website
void visitPage(const char* url) {
    if (url == NULL || url[0] == '\0')
        return;

    // 1. Save the current page in the Back stack
    if (currentPage[0] != '\0')
        saveInStack(&backStack, currentPage);

    // 2. Empty the Forward stack
    stackInit(&forwardStack);

    // 3. The new page becomes the current page
    copyText(currentPage, url);

    // 4. Add the new page to the history
    addHistory(url);
}

// Go to the previous page
int goBack(void) {
    char page[MAX_URL];

    if (stackIsEmpty(&backStack)) {
        printf("No previous page\n");
        return 0;
    }

    // Save the current page in the Forward stack
    saveInStack(&forwardStack, currentPage);

    // Get the last page from the Back stack
    stackPop(&backStack, page);
    copyText(currentPage, page);

    return 1;
}

// Go to the next page
int goForward(void) {
    char page[MAX_URL];

    if (stackIsEmpty(&forwardStack)) {
        printf("No next page\n");
        return 0;
    }

    // Save the current page in the Back stack
    saveInStack(&backStack, currentPage);

    // Get the last page from the Forward stack
    stackPop(&forwardStack, page);
    copyText(currentPage, page);

    return 1;
}

// Open a page from the history by its index
int goToHistory(int index) {
    struct Node* node = getNode(index);

    if (node == NULL)
        return 0;

    visitPage(node->url);

    return 1;
}

// Get the current url
const char* getCurrentURL(void) {
    return currentPage;
}

// Number of pages inside the Back stack
int getBackCount(void) {
    return stackCount(&backStack);
}

// Get a url from the Back stack (0 = the last page we opened)
const char* getBackURL(int index) {
    if (index < 0 || index >= stackCount(&backStack))
        return "";

    return backStack.items[backStack.top - index];
}

// Number of pages inside the Forward stack
int getForwardCount(void) {
    return stackCount(&forwardStack);
}

// Get a url from the Forward stack (0 = the next page)
const char* getForwardURL(int index) {
    if (index < 0 || index >= stackCount(&forwardStack))
        return "";

    return forwardStack.items[forwardStack.top - index];
}

// Print the current page and the two stacks
void displayStacks(void) {
    printf("\nCurrent page: %s\n", currentPage);

    printf("\n--- Back Stack ---\n");
    stackDisplay(&backStack);

    printf("\n--- Forward Stack ---\n");
    stackDisplay(&forwardStack);
}

// ===== Bookmark functions (Doubly Linked List) =====

// Create a new bookmark node and copy the url inside it
struct Bookmark* createBookmark(const char* url) {
    struct Bookmark* newNode = (struct Bookmark*)malloc(sizeof(struct Bookmark));

    if (newNode == NULL) {
        printf("Memory allocation failed\n");
        return NULL;
    }

    copyText(newNode->url, url);
    newNode->prev = NULL;
    newNode->next = NULL;

    return newNode;
}

// Search a url inside the bookmarks and return its node, or NULL
struct Bookmark* findBookmarkWithCS(const char* url) {
    struct Bookmark* temp = bookmarkHead;

    while (temp != NULL) {
        if (isSameTextWithCS(temp->url, url))
            return temp;

        temp = temp->next;
    }

    return NULL;
}

struct Bookmark* findBookmarkWithoutCS(const char* url) {
    struct Bookmark* temp = bookmarkHead;

    while (temp != NULL) {
        if (isSameTextWithoutCS(temp->url, url))
            return temp;

        temp = temp->next;
    }

    return NULL;
}


// Add a website to the bookmarks (no duplicate)
int addBookmark(const char* url) {
    struct Bookmark* newNode;

    if (url == NULL || url[0] == '\0')
        return 0;

    if (findBookmarkWithCS(url) != NULL) {
        printf("This website is already in Bookmarks\n");
        return 0;
    }

    newNode = createBookmark(url);

    if (newNode == NULL)
        return 0;

    if (bookmarkHead == NULL) {     // first bookmark
        bookmarkHead = newNode;
        bookmarkTail = newNode;
    }
    else {                          // add after the last node
        bookmarkTail->next = newNode;
        newNode->prev = bookmarkTail;
        bookmarkTail = newNode;
    }

    return 1;
}

// Delete a bookmark by its url
int deleteBookmark(const char* url) {
    struct Bookmark* node = findBookmarkWithCS(url);

    if (node == NULL) {
        printf("Website not found in Bookmarks\n");
        return 0;
    }

    // First node
    if (node->prev == NULL)
        bookmarkHead = node->next;
    else
        node->prev->next = node->next;

    // Last node
    if (node->next == NULL)
        bookmarkTail = node->prev;
    else
        node->next->prev = node->prev;

    free(node);

    return 1;
}

// Search a page in the bookmarks
int searchBookmarkWithCS(const char* url) {
    struct Bookmark* node = findBookmarkWithCS(url);

    if (node == NULL) {
        printf("Website not found in Bookmarks\n");
        return 0;
    }

    printf("Found in Bookmarks: %s\n", node->url);

    return 1;
}
int searchBookmarkWithoutCS(const char* url) {
    struct Bookmark* node = findBookmarkWithoutCS(url);

    if (node == NULL) {
        printf("Website not found in Bookmarks\n");
        return 0;
    }

    printf("Found in Bookmarks: %s\n", node->url);

    return 1;
}

// Print all the bookmarks
void displayBookmarks(void) {
    int number = 1;
    struct Bookmark* temp = bookmarkHead;

    if (bookmarkHead == NULL) {
        printf("Bookmarks are empty\n");
        return;
    }

    printf("\n===== Bookmarks =====\n");

    while (temp != NULL) {
        printf("%d. %s\n", number, temp->url);
        temp = temp->next;
        number++;
    }
}

// Delete all the bookmarks and free the memory
void clearBookmarks(void) {
    struct Bookmark* temp = bookmarkHead;
    struct Bookmark* nextNode;

    while (temp != NULL) {
        nextNode = temp->next;
        free(temp);
        temp = nextNode;
    }

    bookmarkHead = NULL;
    bookmarkTail = NULL;
}

// Count the bookmarks
int getBookmarkCount(void) {
    int count = 0;
    struct Bookmark* temp = bookmarkHead;

    while (temp != NULL) {
        count++;
        temp = temp->next;
    }

    return count;
}

// Get a bookmark url by its index
const char* getBookmarkURL(int index) {
    int i = 0;
    struct Bookmark* temp = bookmarkHead;

    if (index < 0)
        return "";

    while (temp != NULL && i < index) {
        temp = temp->next;
        i++;
    }

    if (temp == NULL)
        return "";

    return temp->url;
}

// Start with empty bookmarks
void initBookmarks(void) {
    clearBookmarks();
}


// Save Backward Stack , Forward Stack and Current Page to a file

void saveStacksToFile(const char* filename)
{
    FILE* file = fopen(filename, "w");

    int i;

    if (file == NULL)
    {
        printf("Error opening file\n");
        return;
    }

    fprintf(file, "CURRENT:%s\n", currentPage);

    fprintf(file, "BACK:%d\n", backStack.top + 1);

    for (i = 0; i <= backStack.top; i++)
        fprintf(file, "%s\n", backStack.items[i]);

    fprintf(file, "FORWARD:%d\n", forwardStack.top + 1);

    for (i = 0; i <= forwardStack.top; i++)
        fprintf(file, "%s\n", forwardStack.items[i]);

    fclose(file);
}

void loadStacksFromFile(const char* filename)
{
    FILE* file = fopen(filename, "r");
    int i, backCount = 0, forwardCount = 0;
    char line[MAX_URL + 10];

    stackInit(&backStack);
    stackInit(&forwardStack);
    currentPage[0] = '\0';

    if (file == NULL)
        return;

    // Current page
    if (fgets(line, sizeof(line), file) == NULL) { fclose(file); return; }
    sscanf_s(line, "CURRENT:%255s", currentPage, (unsigned)sizeof(currentPage));

    // Back stack
    if (fgets(line, sizeof(line), file) == NULL) { fclose(file); return; }
    sscanf_s(line, "BACK:%d", &backCount);
    for (i = 0; i < backCount; i++)
    {
        if (fgets(line, sizeof(line), file) == NULL) break;
        line[strcspn(line, "\n")] = 0;
        stackPush(&backStack, line);
    }

    // Forward stack
    if (fgets(line, sizeof(line), file) == NULL) { fclose(file); return; }
    sscanf_s(line, "FORWARD:%d", &forwardCount);
    for (i = 0; i < forwardCount; i++)
    {
        if (fgets(line, sizeof(line), file) == NULL) break;
        line[strcspn(line, "\n")] = 0;
        stackPush(&forwardStack, line);
    }

    fclose(file);
}


void saveHistoryToFile(const char* filename)
{
	FILE* file = fopen(filename, "w");
	struct Node* temp = head;
	if (file == NULL)
	{
		printf("Error opening file\n");
		return;
	}
	while (temp != NULL)
	{
		fprintf(file, "%s\n", temp->url);
		temp = temp->next;
	}
	fclose(file);
}

void loadHistoryFromFile(const char* filename)
{
	FILE* file = fopen(filename, "r");
	char line[MAX_URL];
	if (file == NULL)
	{
		
		return;
	}
	clearHistory();
	while (fgets(line, sizeof(line), file))
	{
		line[strcspn(line, "\n")] = 0; // Remove newline character
		addHistory(line);
	}
	fclose(file);
}

void BookmarkToFile(const char* filename)
{
	FILE* file = fopen(filename, "w");
	struct Bookmark* temp = bookmarkHead;
	if (file == NULL)
	{
		printf("Error opening file\n");
		return;
	}
	while (temp != NULL)
	{
		fprintf(file, "%s\n", temp->url);
		temp = temp->next;
	}
	fclose(file);
}

void loadBookmarkFromFile(const char* filename)
{
	FILE* file = fopen(filename, "r");
	char line[MAX_URL];
	if (file == NULL)
	{
		
		return;
	}
	clearBookmarks();
	while (fgets(line, sizeof(line), file))
	{
		line[strcspn(line, "\n")] = 0; // Remove newline character
		addBookmark(line);
	}
	fclose(file);
}


// Summary Report of the Browser History and Bookmarks
void displaySummary(void) {

    printf("\n========== Data Structures Summary ==========\n");

    // Current Page
    printf("\nCurrent Page:\n");
    if (getCurrentURL()[0] != '\0')
        printf("%s\n", getCurrentURL());
    else
        printf("No page is currently open\n");


    // Back Stack
    printf("\nBack Stack:\n");
    printf("Number of pages: %d\n", getBackCount());

    if (getBackCount() > 0)
        printf("Next page to visit: %s\n", getBackURL(0));


    // Forward Stack
    printf("\nForward Stack:\n");
    printf("Number of pages: %d\n", getForwardCount());

    if (getForwardCount() > 0)
        printf("Next page to visit: %s\n", getForwardURL(0));


    // History Doubly Linked List
    printf("\nHistory Doubly Linked List:\n");
    printf("Total visited pages: %d\n", getHistoryCount());

    if (getHistoryCount() > 0) {
        printf("First visited page: %s\n", getHistoryURL(0));
        printf("Last visited page: %s\n", getHistoryURL(getHistoryCount() - 1));
    }


    // Bookmarks Doubly Linked List
    printf("\nBookmarks Doubly Linked List:\n");
    printf("Total bookmarks: %d\n", getBookmarkCount());

    if (getBookmarkCount() > 0) {
        printf("First bookmark: %s\n", getBookmarkURL(0));
        printf("Last bookmark: %s\n", getBookmarkURL(getBookmarkCount() - 1));
    }

    printf("\n=============================================\n");
}
