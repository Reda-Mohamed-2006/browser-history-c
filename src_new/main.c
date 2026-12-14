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
    printf("6.  Search in History With Case Sensitivity\n");
    printf("7.  Search in History Without Case Sensitivity\n");
    printf("8.  Delete a website from History\n");
    printf("9.  Clear History\n");
    printf("10. Add a Bookmark\n");
    printf("11. Display Bookmarks\n");
    printf("12. Search in Bookmarks With Case Sensitivity\n");
    printf("13. Search in Bookmarks Without Case Sensitivity\n");
    printf("14. Show the current page and the stacks\n");
    printf("15. Display Summary Report\n");
    printf("16. Exit\n");
    printf("=====================================\n");
}

int main(void) {

    int choice = 0;
    int c;
    char url[MAX_URL];

    initHistory();
    initBookmarks();

    loadStacksFromFile("stacks.txt");
    loadHistoryFromFile("history.txt");
    loadBookmarkFromFile("bookmarks.txt");

    while (choice != 16) {

        printMenu();
        printf("Enter your choice: ");

        if (scanf_s("%d", &choice) != 1) {
            // remove the wrong input from the buffer
            while ((c = getchar()) != '\n' && c != EOF);

            printf("Invalid choice, try again\n");
            choice = 0;   // so a bad input never counts as an exit choice
            continue;
        }

        switch (choice) {

        case 1:
            printf("Enter the website url: ");
            scanf_s("%255s", url, (unsigned)sizeof(url));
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
            scanf_s("%255s", url, (unsigned)sizeof(url));
            searchHistoryWithCS(url);
            break;

        case 7:
            printf("Enter the website url: ");
            scanf_s("%255s", url, (unsigned)sizeof(url));
            searchHistoryWithoutCS(url);
            break;

        case 8: {
            int index;
            displayHistory();
            printf("Enter the website Number To Delete: ");
            if (scanf_s("%d", &index) != 1) {
                while ((c = getchar()) != '\n' && c != EOF);
                printf("Invalid number\n");
                break;
            }
            if (deleteHistoryAt(index - 1))
                printf("Deleted from History, number of pages: %d\n", getHistoryCount());
            break;
        }

        case 9:
            clearHistory();
            printf("History is empty now, number of pages: %d\n", getHistoryCount());
            break;

        case 10: {
            int index_b;
            const char* urlToAdd;
            displayHistory();
            printf("Enter the website Number To Add To Bookmarks: ");
            if (scanf_s("%d", &index_b) != 1) {
                while ((c = getchar()) != '\n' && c != EOF);
                printf("Invalid number\n");
                break;
            }
            urlToAdd = getHistoryURL(index_b - 1);
            if (addBookmark(urlToAdd))
                printf("Added to Bookmarks, number of bookmarks: %d\n", getBookmarkCount());
            break;
        }

        case 11:
            displayBookmarks();
            break;

        case 12:
            printf("Enter the website url : ");
            scanf_s("%255s", url, (unsigned)sizeof(url));
            searchBookmarkWithCS(url);
            break;

        case 13:
            printf("Enter the website url : ");
            scanf_s("%255s", url, (unsigned)sizeof(url));
            searchBookmarkWithoutCS(url);
            break;

        case 14:
            displayStacks();
            printf("\nNumber of pages in History: %d\n", getHistoryCount());
            break;

        case 15:
            displaySummary();
            break;

        case 16:
            printf("Goodbye\n");
            break;

        default:
            printf("Invalid choice, try again\n");
            break;
        }
    }

    saveStacksToFile("stacks.txt");
    saveHistoryToFile("history.txt");
    BookmarkToFile("bookmarks.txt");

    // free the memory before we exit
    clearHistory();
    clearBookmarks();

    return 0;
}
