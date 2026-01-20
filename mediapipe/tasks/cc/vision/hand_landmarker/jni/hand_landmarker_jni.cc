/* Copyright 2024 Bruno Medeiros
 * Hand Landmarker JNI wrapper for Desktop
 */

#include "mediapipe/tasks/cc/vision/hand_landmarker/jni/hand_landmarker_jni.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "mediapipe/framework/formats/image.h"
#include "mediapipe/framework/formats/image_frame.h"
#include "mediapipe/tasks/cc/vision/hand_landmarker/hand_landmarker.h"

// Debug logging macro - set to 0 to disable
#define JNI_DEBUG 0
#if JNI_DEBUG
#define LOG_DEBUG(fmt, ...) fprintf(stderr, "[MediaPipe JNI] " fmt "\n", ##__VA_ARGS__)
#else
#define LOG_DEBUG(fmt, ...)
#endif

using namespace mediapipe::tasks::vision::hand_landmarker;
using namespace mediapipe::tasks::vision::core;
using namespace mediapipe;

// Wrapper class to hold the HandLandmarker instance
struct HandLandmarkerWrapper {
    std::unique_ptr<HandLandmarker> landmarker;
};

extern "C" {

JNIEXPORT jlong JNICALL Java_com_handtracking_shared_platform_MediaPipeJNI_nativeCreateHandLandmarker(
    JNIEnv* env, jclass clazz, jstring model_path, jint num_hands, jfloat min_confidence) {

    LOG_DEBUG("Creating HandLandmarker with num_hands=%d, min_confidence=%f", num_hands, min_confidence);

    const char* path = env->GetStringUTFChars(model_path, nullptr);
    if (path == nullptr) {
        LOG_DEBUG("ERROR: model_path is null");
        return 0;
    }

    LOG_DEBUG("Model path: %s", path);

    auto options = std::make_unique<HandLandmarkerOptions>();
    options->base_options.model_asset_path = std::string(path);
    options->running_mode = RunningMode::IMAGE;
    options->num_hands = static_cast<int>(num_hands);
    options->min_hand_detection_confidence = static_cast<float>(min_confidence);
    options->min_hand_presence_confidence = static_cast<float>(min_confidence);
    options->min_tracking_confidence = static_cast<float>(min_confidence);

    env->ReleaseStringUTFChars(model_path, path);

    auto landmarker_result = HandLandmarker::Create(std::move(options));
    if (!landmarker_result.ok()) {
        LOG_DEBUG("ERROR: Failed to create HandLandmarker: %s", landmarker_result.status().ToString().c_str());
        return 0;
    }

    auto wrapper = new HandLandmarkerWrapper();
    wrapper->landmarker = std::move(landmarker_result.value());

    LOG_DEBUG("HandLandmarker created successfully, handle=%p", wrapper);
    return reinterpret_cast<jlong>(wrapper);
}

JNIEXPORT jint JNICALL Java_com_handtracking_shared_platform_MediaPipeJNI_nativeProcessFrame(
    JNIEnv* env, jclass clazz, jlong handle, jbyteArray image_data,
    jint width, jint height, jint channels, jfloatArray output_landmarks) {

    static int frame_count = 0;
    frame_count++;
    bool should_log = (frame_count % 60 == 0); // Log every 60 frames

    if (handle == 0) {
        if (should_log) LOG_DEBUG("ERROR: handle is 0");
        return 0;
    }

    auto wrapper = reinterpret_cast<HandLandmarkerWrapper*>(handle);
    if (wrapper == nullptr || wrapper->landmarker == nullptr) {
        if (should_log) LOG_DEBUG("ERROR: wrapper or landmarker is null");
        return 0;
    }

    // Get image data from Java
    jbyte* data = env->GetByteArrayElements(image_data, nullptr);
    if (data == nullptr) {
        if (should_log) LOG_DEBUG("ERROR: failed to get image data");
        return 0;
    }

    int num_pixels = width * height;
    int data_size = num_pixels * channels;

    if (should_log) {
        LOG_DEBUG("Processing frame %d: %dx%d, channels=%d, data_size=%d",
                  frame_count, width, height, channels, data_size);
    }

    // Create ImageFrame from the data
    // MediaPipe expects SRGB format
    ImageFormat::Format format;
    if (channels == 3) {
        format = ImageFormat::SRGB;
    } else if (channels == 4) {
        format = ImageFormat::SRGBA;
    } else {
        if (should_log) LOG_DEBUG("ERROR: unsupported channels=%d", channels);
        env->ReleaseByteArrayElements(image_data, data, JNI_ABORT);
        return 0;
    }

    auto image_frame = std::make_shared<ImageFrame>(
        format, width, height, ImageFrame::kDefaultAlignmentBoundary);

    // Copy pixel data
    uint8_t* dest = image_frame->MutablePixelData();
    memcpy(dest, data, data_size);

    env->ReleaseByteArrayElements(image_data, data, JNI_ABORT);

    // Create Image from ImageFrame
    Image image(image_frame);

    // Perform detection
    auto result = wrapper->landmarker->Detect(image);
    if (!result.ok()) {
        if (should_log) {
            LOG_DEBUG("ERROR: Detect failed: %s", result.status().ToString().c_str());
        }
        return 0;
    }

    const auto& detection_result = result.value();
    int num_hands = detection_result.hand_landmarks.size();

    if (should_log) {
        LOG_DEBUG("Detection result: num_hands=%d", num_hands);
    }

    if (num_hands == 0) {
        return 0;
    }

    // Each hand has 21 landmarks, each landmark has 3 coordinates (x, y, z)
    // Output format: [hand0_landmark0_x, hand0_landmark0_y, hand0_landmark0_z,
    //                 hand0_landmark1_x, hand0_landmark1_y, hand0_landmark1_z, ...]
    const int landmarks_per_hand = 21;
    const int coords_per_landmark = 3;
    const int floats_per_hand = landmarks_per_hand * coords_per_landmark;

    jfloat* output = env->GetFloatArrayElements(output_landmarks, nullptr);
    if (output == nullptr) {
        return num_hands;
    }

    int output_size = env->GetArrayLength(output_landmarks);
    int max_hands = output_size / floats_per_hand;
    int hands_to_copy = std::min(num_hands, max_hands);

    for (int h = 0; h < hands_to_copy; h++) {
        const auto& hand = detection_result.hand_landmarks[h];
        int base_idx = h * floats_per_hand;

        for (int i = 0; i < landmarks_per_hand && i < hand.landmarks.size(); i++) {
            const auto& lm = hand.landmarks[i];
            int idx = base_idx + i * coords_per_landmark;
            output[idx] = lm.x;
            output[idx + 1] = lm.y;
            output[idx + 2] = lm.z;
        }
    }

    env->ReleaseFloatArrayElements(output_landmarks, output, 0);

    return num_hands;
}

JNIEXPORT void JNICALL Java_com_handtracking_shared_platform_MediaPipeJNI_nativeReleaseHandLandmarker(
    JNIEnv* env, jclass clazz, jlong handle) {

    if (handle == 0) {
        return;
    }

    auto wrapper = reinterpret_cast<HandLandmarkerWrapper*>(handle);
    if (wrapper != nullptr) {
        if (wrapper->landmarker != nullptr) {
            wrapper->landmarker->Close();
        }
        delete wrapper;
    }
}

}  // extern "C"
