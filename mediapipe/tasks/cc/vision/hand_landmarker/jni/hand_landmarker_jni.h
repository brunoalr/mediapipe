/* Copyright 2024 Bruno Medeiros
 * Hand Landmarker JNI wrapper for Desktop
 */

#ifndef MEDIAPIPE_TASKS_CC_VISION_HAND_LANDMARKER_JNI_HAND_LANDMARKER_JNI_H_
#define MEDIAPIPE_TASKS_CC_VISION_HAND_LANDMARKER_JNI_HAND_LANDMARKER_JNI_H_

#include <jni.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Class:     com_handtracking_shared_platform_MediaPipeJNI
 * Method:    nativeCreateHandLandmarker
 * Signature: (Ljava/lang/String;IF)J
 */
JNIEXPORT jlong JNICALL Java_com_handtracking_shared_platform_MediaPipeJNI_nativeCreateHandLandmarker
  (JNIEnv *, jclass, jstring, jint, jfloat);

/*
 * Class:     com_handtracking_shared_platform_MediaPipeJNI
 * Method:    nativeProcessFrame
 * Signature: (J[BIII[F)I
 */
JNIEXPORT jint JNICALL Java_com_handtracking_shared_platform_MediaPipeJNI_nativeProcessFrame
  (JNIEnv *, jclass, jlong, jbyteArray, jint, jint, jint, jfloatArray);

/*
 * Class:     com_handtracking_shared_platform_MediaPipeJNI
 * Method:    nativeReleaseHandLandmarker
 * Signature: (J)V
 */
JNIEXPORT void JNICALL Java_com_handtracking_shared_platform_MediaPipeJNI_nativeReleaseHandLandmarker
  (JNIEnv *, jclass, jlong);

#ifdef __cplusplus
}
#endif

#endif  // MEDIAPIPE_TASKS_CC_VISION_HAND_LANDMARKER_JNI_HAND_LANDMARKER_JNI_H_
