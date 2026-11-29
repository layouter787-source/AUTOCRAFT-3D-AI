package com.autocraft.app.core

/**
 * Raw JNI surface. Internal on purpose: use [NativeCore].
 *
 * Signatures must match android/app/src/main/cpp/jni_bridge.cpp. Return conventions:
 *  - status functions return an [ErrorCode] value (0 = success);
 *  - nativeCreatePrimitive returns the new object id (> 0) or -(ErrorCode value).
 */
internal object NativeBridge {
    init {
        System.loadLibrary("autocraft_jni")
    }

    external fun nativeApiVersion(): Int
    external fun nativeCreate(): Long
    external fun nativeDestroy(handle: Long)
    external fun nativeCreatePrimitive(handle: Long, kind: Int, sizeMeters: Float, name: String): Long
    external fun nativeSetTransform(
        handle: Long,
        id: Long,
        tx: Float, ty: Float, tz: Float,
        rx: Float, ry: Float, rz: Float,
        sx: Float, sy: Float, sz: Float,
    ): Int
    external fun nativeDeleteObject(handle: Long, id: Long): Int
    external fun nativeUndo(handle: Long): Int
    external fun nativeRedo(handle: Long): Int
    external fun nativeObjectCount(handle: Long): Long
    external fun nativeCanUndo(handle: Long): Boolean
    external fun nativeCanRedo(handle: Long): Boolean
    external fun nativeLastErrorMessage(handle: Long): String?
}
