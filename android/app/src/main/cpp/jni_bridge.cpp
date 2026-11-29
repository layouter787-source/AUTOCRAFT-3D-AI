// SPDX-License-Identifier: GPL-2.0-or-later
//
// Thin JNI layer over autocraft::Engine. Rules:
//  - no scene logic here, only argument marshalling;
//  - no C++ exception may cross the JNI boundary (Engine never throws; the
//    allocation in nativeCreate is guarded);
//  - errors are returned as negative codes, details via nativeLastErrorMessage;
//  - the Kotlin wrapper serialises access to the handle and guards against use after close.
#include <jni.h>

#include <new>
#include <string>

#include "autocraft/engine.hpp"

namespace {

using autocraft::Engine;
using autocraft::ErrorCode;
using autocraft::ObjectId;
using autocraft::Status;
using autocraft::Transform;

Engine *engine_from(jlong handle)
{
  return reinterpret_cast<Engine *>(handle);
}

jint code_of(const Status &status)
{
  return static_cast<jint>(status.code());
}

}  // namespace

extern "C" {

JNIEXPORT jint JNICALL Java_com_autocraft_app_core_NativeBridge_nativeApiVersion(JNIEnv *, jobject)
{
  return static_cast<jint>(autocraft::kApiVersion);
}

JNIEXPORT jlong JNICALL Java_com_autocraft_app_core_NativeBridge_nativeCreate(JNIEnv *, jobject)
{
  Engine *engine = new (std::nothrow) Engine();
  return reinterpret_cast<jlong>(engine);  // 0 on allocation failure
}

JNIEXPORT void JNICALL Java_com_autocraft_app_core_NativeBridge_nativeDestroy(JNIEnv *,
                                                                              jobject,
                                                                              jlong handle)
{
  delete engine_from(handle);
}

/// Returns the new object id (> 0) or -(ErrorCode) on failure.
JNIEXPORT jlong JNICALL Java_com_autocraft_app_core_NativeBridge_nativeCreatePrimitive(
    JNIEnv *env, jobject, jlong handle, jint kind, jfloat size_m, jstring name)
{
  Engine *engine = engine_from(handle);
  if (name == nullptr) {
    return -static_cast<jlong>(
        engine->reject(ErrorCode::InvalidArgument, "name is null").code());
  }
  const char *chars = env->GetStringUTFChars(name, nullptr);
  if (chars == nullptr) {
    // OutOfMemoryError is pending; it will be thrown when control returns to Kotlin.
    return -static_cast<jlong>(ErrorCode::Internal);
  }
  const std::string name_copy(chars);
  env->ReleaseStringUTFChars(name, chars);

  ObjectId id = 0;
  const Status status = engine->create_primitive_from_code(
      static_cast<int>(kind), static_cast<float>(size_m), name_copy, &id);
  if (!status.ok()) {
    return -static_cast<jlong>(status.code());
  }
  return static_cast<jlong>(id);
}

JNIEXPORT jint JNICALL Java_com_autocraft_app_core_NativeBridge_nativeSetTransform(
    JNIEnv *, jobject, jlong handle, jlong id,
    jfloat tx, jfloat ty, jfloat tz,
    jfloat rx, jfloat ry, jfloat rz,
    jfloat sx, jfloat sy, jfloat sz)
{
  if (id <= 0) {
    return code_of(engine_from(handle)->reject(ErrorCode::InvalidArgument, "invalid object id"));
  }
  Transform transform;
  transform.translation_m = {tx, ty, tz};
  transform.rotation_euler_rad = {rx, ry, rz};
  transform.scale = {sx, sy, sz};
  return code_of(engine_from(handle)->set_transform(static_cast<ObjectId>(id), transform));
}

JNIEXPORT jint JNICALL Java_com_autocraft_app_core_NativeBridge_nativeDeleteObject(JNIEnv *,
                                                                                   jobject,
                                                                                   jlong handle,
                                                                                   jlong id)
{
  if (id <= 0) {
    return code_of(engine_from(handle)->reject(ErrorCode::InvalidArgument, "invalid object id"));
  }
  return code_of(engine_from(handle)->delete_object(static_cast<ObjectId>(id)));
}

JNIEXPORT jint JNICALL Java_com_autocraft_app_core_NativeBridge_nativeUndo(JNIEnv *,
                                                                           jobject,
                                                                           jlong handle)
{
  return code_of(engine_from(handle)->undo());
}

JNIEXPORT jint JNICALL Java_com_autocraft_app_core_NativeBridge_nativeRedo(JNIEnv *,
                                                                           jobject,
                                                                           jlong handle)
{
  return code_of(engine_from(handle)->redo());
}

JNIEXPORT jlong JNICALL Java_com_autocraft_app_core_NativeBridge_nativeObjectCount(JNIEnv *,
                                                                                   jobject,
                                                                                   jlong handle)
{
  return static_cast<jlong>(engine_from(handle)->object_count());
}

JNIEXPORT jboolean JNICALL Java_com_autocraft_app_core_NativeBridge_nativeCanUndo(JNIEnv *,
                                                                                  jobject,
                                                                                  jlong handle)
{
  return engine_from(handle)->can_undo() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL Java_com_autocraft_app_core_NativeBridge_nativeCanRedo(JNIEnv *,
                                                                                  jobject,
                                                                                  jlong handle)
{
  return engine_from(handle)->can_redo() ? JNI_TRUE : JNI_FALSE;
}

/// Messages are sanitised to printable ASCII by the Engine, so NewStringUTF is safe.
JNIEXPORT jstring JNICALL Java_com_autocraft_app_core_NativeBridge_nativeLastErrorMessage(
    JNIEnv *env, jobject, jlong handle)
{
  const std::string message = engine_from(handle)->last_error_message();
  return env->NewStringUTF(message.c_str());
}

}  // extern "C"
