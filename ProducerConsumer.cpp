#include <iostream>
#include <windows.h>

const int BUFFER_SIZE = 5;
int buffer[BUFFER_SIZE];
int in = 0, out = 0;
HANDLE mutex;
HANDLE empty_slots;
HANDLE full_slots;

DWORD WINAPI producer(LPVOID arg) {
    int id = *(int*)arg;

    for (int i = 0; i < 5; i++) {
        int item = id * 10 + i;

        WaitForSingleObject(empty_slots, INFINITE);
        WaitForSingleObject(mutex, INFINITE);

        buffer[in] = item;
        std::cout << "Producer " << id << " produced item " << item << " at index " << in << std::endl;
        in = (in + 1) % BUFFER_SIZE;

        ReleaseMutex(mutex);
        ReleaseSemaphore(full_slots, 1, NULL);

        Sleep(1000);
    }

    return 0;
}
DWORD WINAPI consumer(LPVOID arg) {
    int id = *(int*)arg;

    for (int i = 0; i < 5; i++) {
        WaitForSingleObject(full_slots, INFINITE);
        WaitForSingleObject(mutex, INFINITE);

        int item = buffer[out];
        std::cout << "Consumer " << id << " consumed item " << item << " from index " << out << std::endl;
        out = (out + 1) % BUFFER_SIZE;

        ReleaseMutex(mutex);
        ReleaseSemaphore(empty_slots, 1, NULL);
        Sleep(2000);
    }
    return 0;
}
int main() {
    const int NUM_PRODUCERS = 2;
    const int NUM_CONSUMERS = 2;

    HANDLE producers[NUM_PRODUCERS], consumers[NUM_CONSUMERS];
    int producer_ids[NUM_PRODUCERS], consumer_ids[NUM_CONSUMERS];

    mutex       = CreateMutex(NULL, FALSE, NULL);
    empty_slots = CreateSemaphore(NULL, BUFFER_SIZE, BUFFER_SIZE, NULL);
    full_slots  = CreateSemaphore(NULL, 0, BUFFER_SIZE, NULL);

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        producer_ids[i] = i + 1;
        producers[i] = CreateThread(NULL, 0, producer, &producer_ids[i], 0, NULL);
    }

    for (int i = 0; i < NUM_CONSUMERS; i++) {
        consumer_ids[i] = i + 1;
        consumers[i] = CreateThread(NULL, 0, consumer, &consumer_ids[i], 0, NULL);
    }

    WaitForMultipleObjects(NUM_PRODUCERS, producers, TRUE, INFINITE);
    WaitForMultipleObjects(NUM_CONSUMERS, consumers, TRUE, INFINITE);

    CloseHandle(mutex);
    CloseHandle(empty_slots);
    CloseHandle(full_slots);

    return 0;
}
