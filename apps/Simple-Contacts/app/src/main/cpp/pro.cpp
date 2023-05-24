#include <jni.h>
#include <android/log.h>

#define APPNAME "ContactsAppCPPDemo" // used for logging

extern "C" {
JNIEXPORT jstring /* JNICALL  this code for whatever reason isn't needed but it complains if I don't have it */
    Java_com_simplemobiletools_contacts_pro_activities_MainActivity_00024Companion_getHelloWorldString(
        JNIEnv *env, jobject thiz) {
    jstring result = env->NewStringUTF("Hello From C++");
    __android_log_print(ANDROID_LOG_VERBOSE, APPNAME, "CPP FILE LOG TEST");
    return result;
    }
}
