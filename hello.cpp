#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/input.h>
#include <android/looper.h>
#include <android/log.h>
#include "pixels.hpp"

static void draw(ANativeActivity*, ANativeWindow* window)
{
    ANativeWindow_Buffer buffer{};
    if (ANativeWindow_lock(window, &buffer, nullptr) != 0) return;
    if (buffer.format == WINDOW_FORMAT_RGBA_8888)
        hello_pixels(static_cast<uint32_t*>(buffer.bits),
                     buffer.width, buffer.height, buffer.stride);
    ANativeWindow_unlockAndPost(window);
}

static void window_created(ANativeActivity* activity, ANativeWindow* window)
{
    ANativeWindow_setBuffersGeometry(window, 0, 0, WINDOW_FORMAT_RGBA_8888);
    draw(activity, window);
}

// Consume input so taps cannot leave the application waiting for acknowledgement.
static int input_ready(int, int, void* data)
{
    auto* activity = static_cast<ANativeActivity*>(data);
    auto* queue = static_cast<AInputQueue*>(activity->instance);
    AInputEvent* event = nullptr;
    while (AInputQueue_getEvent(queue, &event) >= 0) {
        if (AInputQueue_preDispatchEvent(queue, event)) continue;
        if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_KEY &&
            AKeyEvent_getKeyCode(event) == AKEYCODE_BACK &&
            AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_UP)
            ANativeActivity_finish(activity);
        AInputQueue_finishEvent(queue, event, 1);
    }
    return 1;
}

static void input_created(ANativeActivity* activity, AInputQueue* queue)
{
    activity->instance = queue;
    AInputQueue_attachLooper(queue, ALooper_prepare(0), 0, input_ready, activity);
}

static void input_destroyed(ANativeActivity* activity, AInputQueue* queue)
{
    AInputQueue_detachLooper(queue);
    activity->instance = nullptr;
}

extern "C" __attribute__((visibility("default")))
void ANativeActivity_onCreate(ANativeActivity* activity, void*, size_t)
{
    __android_log_write(ANDROID_LOG_INFO, "NDKHello", "Hello, world! Native C++ loaded.");
    activity->callbacks->onNativeWindowCreated = window_created;
    activity->callbacks->onNativeWindowResized = draw;
    activity->callbacks->onNativeWindowRedrawNeeded = draw;
    activity->callbacks->onInputQueueCreated = input_created;
    activity->callbacks->onInputQueueDestroyed = input_destroyed;
}
