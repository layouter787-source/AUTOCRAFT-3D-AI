# The JNI surface is bound by name; never rename or strip it.
-keep class com.autocraft.app.core.NativeBridge {
    native <methods>;
}
