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
#include <string>
#include <iostream>
#include <chrono>
#include <thread>


// Stream Parameters
#define STREAM_ARRAY_SIZE 8000000
#define SAMPLES 100000
#define BYTES (2 * STREAM_ARRAY_SIZE * sizeof(float16_t))


// Timed spike parameters
#define SPIKE_INTERVAL 1000  // Interval between spikes in milliseconds
#define SPIKE_DURATION 100   // Duration of each spike in milliseconds

// used for logging
#define APPNAME "ContactsAppCPPDemo"

static float16_t a[STREAM_ARRAY_SIZE], b[STREAM_ARRAY_SIZE];
uint64_t cycles[SAMPLES];

extern "C" {
void sleep_milliseconds(int milliseconds) {
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

void send_timed_spikes() {
    while (true) {
        sleep_milliseconds(SPIKE_INTERVAL);
        sleep_milliseconds(SPIKE_DURATION);
    }
}


extern "C" {    //returns the value of the clock register which is increased every cycle
static inline uint64_t read_pmccntr() {
    uint64_t val;
    asm volatile("mrs %0, cntvct_el0"
            : "=r"(val)); // pmccntr_el0
    return val;
}
}

extern "C" {
static inline uint64_t get_clock_frequency() {      //measures CPU performance
    uint64_t val;
    asm volatile("mrs %0, cntfrq_el0"
            : "=r"(val));
    return val;
}
}

//calculate overhead for time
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

//vector instruction copy function (copies values of one array to another to simulate memory accesses)
extern "C" {
void STREAM_copy_simd() {
    uint32_t i;
#pragma omp parallel for
    for (i = 0; i < STREAM_ARRAY_SIZE; i += 8) {
        float16x8_t v1 = vld1q_f16(&a[i]);
        vst1q_f16(&b[i], v1);
    }
}
}

//array copy function (copies values of one array to another to simulate memory accesses)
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
std::string encryptData(std::string text) {
    std::string binary = "";
    for (char c: text) {
        binary += std::bitset<8>(c).flip().to_string();    //turn every char into an 8 bit representation and then flip all bits
    }
    return binary;
}
}

extern "C" {
JNIEXPORT jint JNICALL
Java_com_simplemobiletools_notes_pro_activities_MainActivity_00024Companion_transmitter(JNIEnv *env, jobject thiz) {

    uint64_t dtMin, start, end, hz;
    uint32_t i, sample_count;
    double total_time = 0;

    dtMin = calibrate();

    // Warmup
    for (i = 0; i < 1000; i++) {
        STREAM_copy_simd();
    }

    std::thread spike_thread(send_timed_spikes);  // Create a thread for timed spikes

    // Run for a fixed number of iterations
    for (sample_count = 0; sample_count < SAMPLES; sample_count++) {
        start = read_pmccntr();

        STREAM_copy_simd();

        end = read_pmccntr();

        cycles[sample_count] = end - start - dtMin;
    }

    spike_thread.join();  // Wait for the spike thread to finish

    double time, bw;
    hz = get_clock_frequency();
    for (i = 0; i < sample_count; i++) {
        time = (double) cycles[i] / hz;
        bw = BYTES / time / (1024 * 1024 * 1024);
        total_time = total_time + time;
    }

    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "CPP FILE LOG TEST");
    return 0;
}
}
}
//
//extern "C" {
//JNIEXPORT jint /* JNICALL  this code for whatever reason isn't needed but it complains if I don't have it */
//    Java_com_simplemobiletools_contacts_pro_activities_MainActivity_00024Companion_transmitter(JNIEnv *env, jobject thiz, jobjectArray contacts) {
//
//        int stringCount = env->GetArrayLength(contacts);    // get length of array
//        std::string contactData[stringCount];   // make local array of same size
//
//        for (int x = 0; x < stringCount; x++) { //copy all contact data from the jobjectArray into a c string array
//            jstring string = (jstring) (env->GetObjectArrayElement(contacts, x));   // get the value from index x
//
//            // awful looking copying method
//            jboolean isCopy;
//            const char *convertedValue = (env)->GetStringUTFChars(string, &isCopy);
//            std::string str = convertedValue;
//            contactData[x] = str;
//            //current attempt is casting string to char array bc that's the format that java expects for logcat
//            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "%s", str.c_str());   //print to logcat for proof
//        }
//
//        //encrypt data:
//        for(int y = 0; y < stringCount; y++){
//            std::string encryptedStr = encryptData(contactData[y]);
//            __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "%s", encryptedStr.c_str());   //print to logcat for proof
//        }
//
//        const int LOOPS = 10000;    //how many times we want to perform the memory access loop
//        uint64_t cycles_per_loop[LOOPS];
//        uint64_t dtMin, start, end, hz;
//        uint32_t i, loop_num;
//        double total_time = 0;
//
//        // Get the smallest overhead for measuring time
//        dtMin = calibrate();
//
//        // Warmup, choose which array copy function to use
//        for (i = 0; i < 1000; i++)
//        {
//            STREAM_copy_simd();
//            // STREAM_copy();
//        }
//        // perform array copy and record the time it takes to do so
//         for (loop_num = 0; loop_num < LOOPS; loop_num++){
//             start = read_pmccntr();
//             STREAM_copy_simd();
//             end = read_pmccntr();
//
//             cycles_per_loop[loop_num] = end - start - dtMin;
//         }
//
//        double time, bw;
//        hz = get_clock_frequency();
//        for (i = 0; i < loop_num; i++)
//        {
//            time = (double)cycles_per_loop[i] / hz;
//            bw = BYTES / time / (1024 * 1024 * 1024);
//            //printf("%lu,%f,%f,%f\n", iterations[i], time, bw, total_time);
//            total_time = total_time + time;
//        }
//        //jstring result = env->NewStringUTF("Hello From C++");
//        __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "CPP FILE LOG TEST");
//        return 0;
//    }
//}
