#include <jni.h>
#include <android/log.h>
#include <arm_neon.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/shm.h>
#include <arm_fp16.h>
#include <android/sharedmem.h>
#include <android/sharedmem_jni.h>

// Stream Parameters
#define STREAM_ARRAY_SIZE 8000000
#define SAMPLES 100000
#define FIXED_RUN 1
#define BYTES (2 * STREAM_ARRAY_SIZE * sizeof(float16_t))

// Shared Memory Parameters
#define NAME "/trt-share"
#define SIZE sizeof(int)

// used for logging
#define APPNAME "NotesAppCPPDemo"

static float16_t a[STREAM_ARRAY_SIZE], b[STREAM_ARRAY_SIZE];
static uint64_t cycles[SAMPLES], iterations[SAMPLES];

extern "C" {
static inline uint64_t read_pmccntr() {
    uint64_t val;
    asm volatile("mrs %0, cntvct_el0"
            : "=r"(val)); // pmccntr_el0
    return val;
}
}

extern "C" {
static inline uint64_t get_clock_frequency() {
    uint64_t val;
    asm volatile("mrs %0, cntfrq_el0"
            : "=r"(val));
    return val;
}
}

extern "C" {
static uint64_t calibrate() {
    /* calibrate the overhead for measuring time */
    uint64_t dtMin = 0xFFFFFFFFFFFFFFFF;
    uint64_t t0, t1, i;
    for (i = 0; i < 100; i++) {
        t0 = read_pmccntr();
        t1 = read_pmccntr();
        dtMin = ((t1 - t0) < dtMin) ? t1 - t0 : dtMin;
    }
    return dtMin;
}
}

extern "C" {
//void STREAM_copy_simd() {
//    uint32_t i, index;
//#pragma omp parallel for
//    for (i = 0; i < STREAM_ARRAY_SIZE; i += 8) {
//        float16x8_t v1 = vld1q_f16(&a[i]);
//        vst1q_f16(&b[i], v1);
//    }
//}
void STREAM_copy_simd() {
    uint32_t i, index;
#pragma omp parallel for
    for (i = 0; i < STREAM_ARRAY_SIZE; i += 8) {
        b[i] = a[i];
        b[i + 1] = a[i + 1];
        b[i + 2] = a[i + 2];
        b[i + 3] = a[i + 3];
        b[i + 4] = a[i + 4];
        b[i + 5] = a[i + 5];
        b[i + 6] = a[i + 6];
        b[i + 7] = a[i + 7];
    }
}
}

extern "C" {
void STREAM_copy() {
    uint32_t i;
#pragma omp parallel for
    for (i = 0; i < STREAM_ARRAY_SIZE; i++) {
        b[i] = a[i];
    }
}
}


extern "C" {
JNIEXPORT jint JNICALL
Java_com_simplemobiletools_notes_pro_activities_MainActivity_00024Companion_receiver(JNIEnv *env,
                                                                                     jobject thiz) {
    uint64_t dtMin, start, end, hz;
    uint32_t i, j, sample_count;
    double total_time = 0;
    int temp_iteration;

    // Get the smallest overhead for measuring time
    dtMin = calibrate();

    // Warmup
    for (i = 0; i < 1000; i++) {
        STREAM_copy_simd();
        // STREAM_copy();
    }

    if (FIXED_RUN) {
        // Create shared memory region
        int fd = ASharedMemory_create("my_shm_region", 1024 * 1024);
        __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "In Notes App");
        if (fd < 0) {
            perror("shm_open()");
            return 1;
        }
        // Map shared memory to access iteration variable
        int *iteration = (int *) mmap(0, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

        *iteration = -2;
        temp_iteration = -1;

        uint64_t previous_time = 0; // Previous execution time
        uint64_t threshold = 1000; // Adjust the threshold value as needed

        sample_count = 0;
        // Run for a fixed number of iterations
        for (sample_count = 0; sample_count < SAMPLES; sample_count++) {
            start = read_pmccntr();
            STREAM_copy_simd();
            end = read_pmccntr();

            cycles[sample_count] = end - start - dtMin;
            iterations[sample_count] = sample_count;

            if (temp_iteration != -2) {
                cycles[sample_count] = end - start - dtMin;
                iterations[sample_count++] = temp_iteration;

                // Check if the execution time has increased significantly
                if (previous_time > 0 && (end - start - dtMin) > (previous_time + threshold)) {
                    // Memory operation performance drop detected
                    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "Memory operation performance drop detected!");
                }
                else{
                    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "Previous time: %lu", previous_time);
                    printf("Previous time: %lu\n", previous_time);
                }
                previous_time = end - start - dtMin;
            }
        }
    } else {
        // Create shared memory region
        int fd = ASharedMemory_create("my_shm_region", 1024 * 1024);
        __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "In Notes App");
        if (fd < 0) {
            perror("shm_open()");
            return 1;
        }
        // Map shared memory to access iteration variable
        printf("Please print");
        int *iteration = (int *) mmap(0, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

        *iteration = -2;
        temp_iteration = -2;

        uint64_t previous_time = 0; // Previous execution time
        uint64_t threshold = 1000; // Adjust the threshold value as needed

        sample_count = 0;
        __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "Before loop");
        while (temp_iteration != -1 && sample_count < SAMPLES) {
            temp_iteration = *iteration;
            start = read_pmccntr();
            STREAM_copy_simd();
            end = read_pmccntr();

            if (temp_iteration != -2) {
                cycles[sample_count] = end - start - dtMin;
                iterations[sample_count++] = temp_iteration;

                // Check if the execution time has increased significantly
                if (previous_time > 0 && (end - start - dtMin) > (previous_time + threshold)) {
                    // Memory operation performance drop detected
                    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "Memory operation performance drop detected!");
                }
                else{
                    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "Previous time: %lu", previous_time);
                    printf("Previous time: %lu\n", previous_time);
                }
                previous_time = end - start - dtMin;
            }
        }

        // Unmap shared memory
        munmap(iteration, SIZE);
        close(fd);
    }

    double time, bw;
    hz = get_clock_frequency();
    for (i = 0; i < sample_count; i++) {
        time = (double) cycles[i] / hz;
        bw = BYTES / time / (1024 * 1024 * 1024);
        printf("%lu,%f,%f,%f\n", iterations[i], time, bw, total_time);
        total_time = total_time + time;
    }
    //jstring result = env->NewStringUTF("Hello From C++");
    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "CPP FILE LOG TEST");
    return 0;
}
}
