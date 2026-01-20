package(default_visibility = ["//visibility:public"])

cc_binary(
    name = "libmediapipe_hand_landmarker_jni.dylib",
    linkshared = True,
    linkstatic = True,
    linkopts = select({
        "@platforms//os:macos": [
            # Export only JNI symbols, hide everything else including protobuf
            "-Wl,-exported_symbol,_Java_*",
            "-Wl,-dead_strip",
        ],
        "//conditions:default": [],
    }),
    deps = [
        ":hand_landmarker_jni",
        "@bazel_tools//tools/jdk:jni",
    ],
)

cc_library(
    name = "hand_landmarker_jni",
    srcs = ["hand_landmarker_jni.cc"],
    hdrs = ["hand_landmarker_jni.h"],
    deps = [
        "//mediapipe/framework/formats:image",
        "//mediapipe/framework/formats:image_frame",
        "//mediapipe/tasks/cc/vision/hand_landmarker:hand_landmarker",
        "@bazel_tools//tools/jdk:jni",
    ],
    alwayslink = True,
)
