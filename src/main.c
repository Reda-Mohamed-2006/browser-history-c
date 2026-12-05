#include <stdio.h>
#include "history.h"

// Print the main menu
void printMenu(void) {
    printf("\n========== Browser History ==========\n");
    printf("1.  Visit a new website\n");
    printf("2.  Back\n");
    printf("3.  Forward\n");
    printf("4.  Display History\n");
    printf("5.  Display History in reverse\n");
    printf("6.  Search in History\n");
    printf("7.  Delete a website from History\n");
    printf("8.  Clear History\n");
    printf("9.  Add a Bookmark\n");
    printf("10. Delete a Bookmark\n");
    printf("11. Display Bookmarks\n");
    printf("12. Search in Bookmarks\n");
    printf("13. Show the current page and the stacks\n");
    printf("14. Exit\n");
    printf("=====================================\n");
}

int main(void) {
    int choice = 0;
    int c;
    char url[MAX_URL];

    initHistory();
    initBookmarks();

    while (choice != 14) {
        printMenu();
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            // remove the wrong input from the buffer
            while ((c = getchar()) != '\n' && c != EOF);

            printf("Invalid choice, try again\n");
            continue;
        }

        switch (choice) {

        case 1:
            printf("Enter the website url: ");
            scanf("%255s", url);
            visitPage(url);
            printf("Current page: %s\n", getCurrentURL());
            break;

        case 2:
            if (goBack())
                printf("Current page: %s\n", getCurrentURL());
            break;

        case 3:
            if (goForward())
                printf("Current page: %s\n", getCurrentURL());
            break;

        case 4:
            displayHistory();
            break;

        case 5:
            displayHistoryReverse();
            break;

        case 6:
            printf("Enter the website url: ");
            scanf("%255s", url);
            searchHistory(url);
            break;

        case 7:
            printf("Enter the website url: ");
            scanf("%255s", url);
            if (deleteHistory(url))
                printf("Deleted from History, number of pages: %d\n", getHistoryCount());
            break;

        case 8:
            clearHistory();
            printf("History is empty now, number of pages: %d\n", getHistoryCount());
            break;

        case 9:
            printf("Enter the website url: ");
            scanf("%255s", url);
            if (addBookmark(url))
                printf("Added to Bookmarks, number of bookmarks: %d\n", getBookmarkCount());
            break;

        case 10:
            printf("Enter the website url: ");
            scanf("%255s", url);
            if (deleteBookmark(url))
                printf("Deleted from Bookmarks, number of bookmarks: %d\n", getBookmarkCount());
            break;

        case 11:
            displayBookmarks();
            break;

        case 12:
            printf("Enter the website url: ");
            scanf("%255s", url);
            searchBookmark(url);
            break;

        case 13:
            displayStacks();
            printf("\nNumber of pages in History: %d\n", getHistoryCount());
            break;

        case 14:
            printf("Goodbye\n");
            break;

        default:
            printf("Invalid choice, try again\n");
            break;
        }
    }

    // free the memory before we exit
    clearHistory();
    clearBookmarks();

    return 0;
}
