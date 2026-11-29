package com.autocraft.app.core

/** Mirrors autocraft::ErrorCode. The numeric values are a stable contract. */
enum class ErrorCode(val value: Int) {
    OK(0),
    INVALID_ARGUMENT(1),
    NON_FINITE_VALUE(2),
    LIMIT_EXCEEDED(3),
    NOT_FOUND(4),
    NOTHING_TO_UNDO(5),
    NOTHING_TO_REDO(6),
    INTERNAL(7),
    ;

    companion object {
        fun fromValue(value: Int): ErrorCode = entries.firstOrNull { it.value == value } ?: INTERNAL
    }
}

sealed interface CoreResult<out T> {
    data class Ok<out T>(val value: T) : CoreResult<T>
    data class Err(val code: ErrorCode, val message: String) : CoreResult<Nothing>
}

/** Mirrors autocraft::PrimitiveKind. */
enum class Primitive(val code: Int) {
    CUBE(0),
    PLANE(1),
}

/** Meters for lengths, radians for angles. */
data class Vec3(val x: Float, val y: Float, val z: Float)

data class Transform(
    val translationM: Vec3 = Vec3(0f, 0f, 0f),
    val rotationEulerRad: Vec3 = Vec3(0f, 0f, 0f),
    val scale: Vec3 = Vec3(1f, 1f, 1f),
)

/**
 * Safe Kotlin wrapper over the native engine.
 *
 * All access is serialised on this instance, so [close] can never race with a
 * running native call; calls after [close] return an INTERNAL error instead of
 * touching freed memory. Native calls are cheap today; run them off the main
 * thread anyway (see CoreViewModel) so heavy tools can be added without UI jank.
 */
class NativeCore private constructor(private var handle: Long) : AutoCloseable {

    private inline fun <T> withHandle(block: (Long) -> CoreResult<T>): CoreResult<T> =
        synchronized(this) {
            if (handle == 0L) {
                CoreResult.Err(ErrorCode.INTERNAL, "core is closed")
            } else {
                block(handle)
            }
        }

    private fun failure(code: Int, handle: Long): CoreResult.Err =
        CoreResult.Err(ErrorCode.fromValue(code), NativeBridge.nativeLastErrorMessage(handle) ?: "")

    private fun unitResult(code: Int, handle: Long): CoreResult<Unit> =
        if (code == 0) CoreResult.Ok(Unit) else failure(code, handle)

    /** Returns the new object id. */
    fun createPrimitive(kind: Primitive, sizeMeters: Float, name: String): CoreResult<Long> =
        withHandle { h ->
            val result = NativeBridge.nativeCreatePrimitive(h, kind.code, sizeMeters, name)
            if (result > 0L) {
                CoreResult.Ok(result)
            } else {
                val code = (-result).toInt()
                failure(if (code == 0) ErrorCode.INTERNAL.value else code, h)
            }
        }

    fun setTransform(id: Long, transform: Transform): CoreResult<Unit> = withHandle { h ->
        val t = transform.translationM
        val r = transform.rotationEulerRad
        val s = transform.scale
        unitResult(
            NativeBridge.nativeSetTransform(h, id, t.x, t.y, t.z, r.x, r.y, r.z, s.x, s.y, s.z),
            h,
        )
    }

    fun deleteObject(id: Long): CoreResult<Unit> = withHandle { h ->
        unitResult(NativeBridge.nativeDeleteObject(h, id), h)
    }

    fun undo(): CoreResult<Unit> = withHandle { h -> unitResult(NativeBridge.nativeUndo(h), h) }

    fun redo(): CoreResult<Unit> = withHandle { h -> unitResult(NativeBridge.nativeRedo(h), h) }

    fun objectCount(): Long = synchronized(this) {
        if (handle == 0L) 0L else NativeBridge.nativeObjectCount(handle)
    }

    fun canUndo(): Boolean = synchronized(this) {
        handle != 0L && NativeBridge.nativeCanUndo(handle)
    }

    fun canRedo(): Boolean = synchronized(this) {
        handle != 0L && NativeBridge.nativeCanRedo(handle)
    }

    override fun close() {
        synchronized(this) {
            if (handle != 0L) {
                NativeBridge.nativeDestroy(handle)
                handle = 0L
            }
        }
    }

    companion object {
        /** Must equal autocraft::kApiVersion in android/core/include/autocraft/engine.hpp. */
        const val EXPECTED_API_VERSION = 1

        fun create(): NativeCore {
            val version = NativeBridge.nativeApiVersion()
            check(version == EXPECTED_API_VERSION) {
                "Native API version $version does not match expected $EXPECTED_API_VERSION"
            }
            val handle = NativeBridge.nativeCreate()
            check(handle != 0L) { "Failed to allocate the native engine" }
            return NativeCore(handle)
        }
    }
}
