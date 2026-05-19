#include <iostream>
#include <windows.h>

int reader_count = 0;
int shared_data = 0;

HANDLE mutex;
HANDLE write_semaphore;
HANDLE console_mutex; 

DWORD WINAPI reader(LPVOID arg) {
    int id = *(int*)arg;

    WaitForSingleObject(mutex, INFINITE);
    reader_count++;
    if (reader_count == 1)
        WaitForSingleObject(write_semaphore, INFINITE);
    ReleaseMutex(mutex);

    WaitForSingleObject(console_mutex, INFINITE); 
    std::cout << "Reader " << id << " is reading shared data: " << shared_data << "\n";
    ReleaseMutex(console_mutex); 
    
    Sleep(1000);

    WaitForSingleObject(mutex, INFINITE);
    reader_count--;
    if (reader_count == 0)
        ReleaseSemaphore(write_semaphore, 1, NULL);
    ReleaseMutex(mutex);

    return 0;
}

DWORD WINAPI writer(LPVOID arg) {
    int id = *(int*)arg;

    WaitForSingleObject(write_semaphore, INFINITE);

    shared_data += 10;
    
    WaitForSingleObject(console_mutex, INFINITE); 
    std::cout << "Writer " << id << " wrote shared data: " << shared_data << "\n";
    ReleaseMutex(console_mutex); 
    
    Sleep(1000);
    ReleaseSemaphore(write_semaphore, 1, NULL);
    return 0;
}
int main() {
    const int NUM_READERS = 5;
    const int NUM_WRITERS = 2;

    HANDLE readers[NUM_READERS], writers[NUM_WRITERS];
    int reader_ids[NUM_READERS], writer_ids[NUM_WRITERS];

    mutex = CreateMutex(NULL, FALSE, NULL);
    write_semaphore = CreateSemaphore(NULL, 1, 1, NULL);
    console_mutex = CreateMutex(NULL, FALSE, NULL); 

    for (int i = 0; i < NUM_READERS; i++) {
        reader_ids[i] = i + 1;
        readers[i] = CreateThread(NULL, 0, reader, &reader_ids[i], 0, NULL);
    }

    for (int i = 0; i < NUM_WRITERS; i++) {
        writer_ids[i] = i + 1;
        writers[i] = CreateThread(NULL, 0, writer, &writer_ids[i], 0, NULL);
    }

    WaitForMultipleObjects(NUM_READERS, readers, TRUE, INFINITE);
    WaitForMultipleObjects(NUM_WRITERS, writers, TRUE, INFINITE);

    CloseHandle(mutex);
    CloseHandle(write_semaphore);
    CloseHandle(console_mutex); 
    return 0;
}
