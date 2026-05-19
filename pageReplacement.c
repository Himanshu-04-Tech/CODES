#include <stdio.h>

void fifo(int pages[], int n, int frames) {
    int frame[frames];
    for(int i = 0; i < frames; i++) frame[i] = -1;

    int faults = 0, index = 0;

    for(int i = 0; i < n; i++) {
        int found = 0;

        for(int j = 0; j < frames; j++) {
            if(frame[j] == pages[i]) {
                found = 1;
                break;
            }
        }

        if(!found) {
            frame[index] = pages[i];
            index = (index + 1) % frames;
            faults++;
        }
    }

    printf("FIFO Page Faults = %d\n", faults);
}   

void lru(int pages[], int n, int frames) {
    int frame[frames], recent[frames];

    for(int i = 0; i < frames; i++) {
        frame[i] = -1;
        recent[i] = -1;
    }

    int faults = 0;

    for(int i = 0; i < n; i++) {
        int found = 0;

        for(int j = 0; j < frames; j++) {
            if(frame[j] == pages[i]) {
                found = 1;
                recent[j] = i;
                break;
            }
        }

        if(!found) {
            int lruIndex = 0;

            for(int j = 1; j < frames; j++) {
                if(recent[j] < recent[lruIndex])
                    lruIndex = j;
            }

            frame[lruIndex] = pages[i];
            recent[lruIndex] = i;
            faults++;
        }
    }

    printf("LRU Page Faults = %d\n", faults);
}

void optimal(int pages[], int n, int frames) {
    int frame[frames];
    for(int i = 0; i < frames; i++) frame[i] = -1;
    int faults = 0;
    for(int i = 0; i < n; i++) {
        int found = 0;

        for(int j = 0; j < frames; j++) {
            if(frame[j] == pages[i]) {
                found = 1;
                break;
            }
        }
        if(!found) {
            int replaceIndex = -1, farthest = i + 1;

            for(int j = 0; j < frames; j++) {
                int k;
                for(k = i + 1; k < n; k++) {
                    if(frame[j] == pages[k])
                        break;
                }
                if(k == n) {
                    replaceIndex = j;
                    break;
                }
                if(k > farthest) {
                    farthest = k;
                    replaceIndex = j;
                }
            }
            if(replaceIndex == -1)
                replaceIndex = 0;

            frame[replaceIndex] = pages[i];
            faults++;
        }
    }
    printf("Optimal Page Faults = %d\n", faults);
}

int main() {
    int n, frames;

    printf("Enter number of pages: ");
    scanf("%d", &n);

    int pages[n];

    printf("Enter page reference string: ");
    for(int i = 0; i < n; i++)
        scanf("%d", &pages[i]);

    printf("Enter number of frames: ");
    scanf("%d", &frames);

    printf("\nPage Replacement Results:\n");
    printf("\n");

    fifo(pages, n, frames);
    lru(pages, n, frames);
    optimal(pages, n, frames);

    return 0;
}