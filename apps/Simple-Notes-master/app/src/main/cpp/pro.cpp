#include <jni.h>
#include <android/log.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>

#define APPNAME "NotesAppCPPDemo"
#define SHARED_MEMORY_FILE "/data/data/com.example.myapp/shared_memory"
#define SIZE sizeof(int)


extern "C" JNIEXPORT jint JNICALL
Java_com_simplemobiletools_notes_pro_activities_MainActivity_00024Companion_startMonitoring(
        JNIEnv *env, jobject thiz) {
    // Open the shared memory region
    printf("This is a log message");
    __android_log_print(ANDROID_LOG_ERROR, APPNAME, "In the Notes app cpp file"); // I need this to test that the code is running
    int fd = open(SHARED_MEMORY_FILE, O_RDONLY);
    if (fd < 0) {
        __android_log_print(ANDROID_LOG_ERROR, APPNAME, "Failed to open shared memory");
        return -1;
    }

    // Map the shared memory into the process address space
    void* ptr = mmap(NULL, SIZE, PROT_READ, MAP_SHARED, fd, 0);
    if (ptr == MAP_FAILED) {
        __android_log_print(ANDROID_LOG_ERROR, APPNAME, "Failed to mmap shared memory");
        close(fd);
        return -1;
    }

    int* iteration = static_cast<int*>(ptr);
    int prevIteration = *iteration;  // Store the initial iteration value

    while (prevIteration != -1) {
        // Check for changes in the iteration value
        if (*iteration != prevIteration) {
            __android_log_print(ANDROID_LOG_INFO, APPNAME, "Iteration changed: %d", *iteration);
            prevIteration = *iteration;
        }
        sleep(1);  // Wait for 1 second before checking again
    }

    // Cleanup: Unmap the shared memory and close the file descriptor
    munmap(ptr, SIZE);
    close(fd);

    return 0;
}


