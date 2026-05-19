#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#define NUM_PHILOSOPHERS 5

HANDLE forks[NUM_PHILOSOPHERS];
HANDLE dining_semaphore;

void think(int id) { 
    printf("Philosopher %d is thinking.\n", id);
    Sleep((rand() % 3 + 1) * 1000);
}

void eat(int id) {
    printf("Philosopher %d is eating.\n", id);
    Sleep((rand() % 3 + 1) * 1000);
}

DWORD WINAPI philosopher(LPVOID arg) {
    int id = *(int*)arg;
    int left  = id;
    int right = (id + 1) % NUM_PHILOSOPHERS;

    while (1) {
        think(id);

        WaitForSingleObject(dining_semaphore, INFINITE);

        WaitForSingleObject(forks[left], INFINITE);
        printf("Philosopher %d picked up left fork %d\n", id, left);

        WaitForSingleObject(forks[right], INFINITE);
        printf("Philosopher %d picked up right fork %d\n", id, right);

        eat(id);

        ReleaseMutex(forks[right]);
        printf("Philosopher %d put down right fork %d\n", id, right);

        ReleaseMutex(forks[left]);
        printf("Philosopher %d put down left fork %d\n", id, left);

        ReleaseSemaphore(dining_semaphore, 1, NULL);
    }

    return 0;
}

int main() {
    HANDLE philosophers[NUM_PHILOSOPHERS];
    int ids[NUM_PHILOSOPHERS];

    dining_semaphore = CreateSemaphore(NULL, NUM_PHILOSOPHERS - 1, NUM_PHILOSOPHERS - 1, NULL);

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        forks[i] = CreateMutex(NULL, FALSE, NULL);
    }

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        ids[i] = i;
        philosophers[i] = CreateThread(NULL, 0, philosopher, &ids[i], 0, NULL);
    }

    WaitForMultipleObjects(NUM_PHILOSOPHERS, philosophers, TRUE, INFINITE);

    for (int i = 0; i < NUM_PHILOSOPHERS; i++) {
        CloseHandle(forks[i]);
    }

    CloseHandle(dining_semaphore);

    return 0;
}