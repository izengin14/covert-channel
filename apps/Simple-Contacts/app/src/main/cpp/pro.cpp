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
#include <string>
#include <iostream>

// Stream Parameters
#define STREAM_ARRAY_SIZE 8000000
#define SAMPLES 100000
#define FIXED_RUN 0
#define BYTES (2 * STREAM_ARRAY_SIZE * sizeof(float16_t))

// Shared Memory Parameters
#define NAME "/trt-share"
#define SIZE sizeof(int)

// used for logging
#define APPNAME "ContactsAppCPPDemo"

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
    void STREAM_copy_simd() {
        uint32_t i, index;
    #pragma omp parallel for
        for (i = 0; i < STREAM_ARRAY_SIZE; i += 8) {
            float16x8_t v1 = vld1q_f16(&a[i]);
            vst1q_f16(&b[i], v1);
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
    JNIEXPORT jint /* JNICALL  this code for whatever reason isn't needed but it complains if I don't have it */
    Java_com_simplemobiletools_contacts_pro_activities_MainActivity_00024Companion_transmitter(JNIEnv *env, jobject thiz, jobjectArray contacts) {
        //note: we may need to change the contacts param to a different type
        uint64_t dtMin, start, end, hz;
        uint32_t i, j, sample_count;
        double total_time = 0;
        int temp_iteration;

        // Get the smallest overhead for measuring time
        dtMin = calibrate();

        // kotlin passthrough of contacts
            // get length of array
        int stringCount = env->GetArrayLength(contacts);
            // make local array of same size
        std::string contactData[stringCount];

        // since i is a defined var, using x instead
        for (int x=0; x<stringCount; x++) {
            // get the value from index x
            jstring string = (jstring) (env->GetObjectArrayElement(contacts, x));

            // awful looking copying method
            jboolean isCopy;
            const char *convertedValue = (env)->GetStringUTFChars(string, &isCopy);
            std::string str = convertedValue;
            // store it in contact data
            contactData[x] = str;
            // print to logcat for proof
            //          current attempt is casting string to char array bc that's the format that java expects for logcat
            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "%s", str.c_str());
        }

        // Warmup
        for (i = 0; i < 1000; i++)
        {
            STREAM_copy_simd();
            // STREAM_copy();
        }

        if (FIXED_RUN)
        {
            // Run for a fixed number of iterations
            for (sample_count = 0; sample_count < SAMPLES; sample_count++)
            {
                start = read_pmccntr();
                STREAM_copy_simd();
                end = read_pmccntr();

                cycles[sample_count] = end - start - dtMin;
                iterations[sample_count] = sample_count;
            }
        }
        else
        {
            int fd = ASharedMemory_create("my_shm_region", 1024 * 1024);
            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "fd established");
            if (fd < 0)
            {
                __android_log_print(ANDROID_LOG_FATAL, APPNAME, "shared mem error");
                return 1;
            }

            int *iteration = (int *)mmap(0, SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

            *iteration = -2;
            temp_iteration = -2;

            sample_count = 0;
            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "iter loop start");
            while (temp_iteration != -1 && sample_count < SAMPLES)
            {

                temp_iteration = *iteration;
                start = read_pmccntr();
                STREAM_copy_simd();
                end = read_pmccntr();

                if (temp_iteration != -2)
                {
                    cycles[sample_count] = end - start - dtMin;
                    iterations[sample_count++] = temp_iteration;
                }
            }

            munmap(iteration, SIZE);
            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "end of loop");
            close(fd);
            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "close fd completed");
        }

        double time, bw;
        hz = get_clock_frequency();
        for (i = 0; i < sample_count; i++)
        {
            time = (double)cycles[i] / hz;
            bw = BYTES / time / (1024 * 1024 * 1024);
            printf("%lu,%f,%f,%f\n", iterations[i], time, bw, total_time);
            total_time = total_time + time;
        }
        //jstring result = env->NewStringUTF("Hello From C++");
        __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "CPP FILE LOG TEST");
        return 0;
    }
}
