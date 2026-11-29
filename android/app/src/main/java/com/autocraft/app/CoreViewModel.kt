package com.autocraft.app

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.autocraft.app.core.CoreResult
import com.autocraft.app.core.NativeCore
import com.autocraft.app.core.Primitive
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch

data class UiState(
    val apiVersion: Int,
    val objectCount: Long = 0,
    val canUndo: Boolean = false,
    val canRedo: Boolean = false,
    val message: String = "",
)

/**
 * Owns the native engine for the lifetime of the screen (survives rotation) and
 * runs every native call on a single background thread, never on the main thread.
 */
@OptIn(ExperimentalCoroutinesApi::class)
class CoreViewModel : ViewModel() {
    private val core = NativeCore.create()
    private val coreDispatcher = Dispatchers.Default.limitedParallelism(1)

    private val _state = MutableStateFlow(UiState(apiVersion = NativeCore.EXPECTED_API_VERSION))
    val state: StateFlow<UiState> = _state.asStateFlow()

    // Only touched from coreDispatcher.
    private var cubeCounter = 0

    fun addCube() = submit {
        cubeCounter += 1
        core.createPrimitive(Primitive.CUBE, 1f, "Cube $cubeCounter")
    }

    fun undo() = submit { core.undo() }

    fun redo() = submit { core.redo() }

    private fun submit(operation: () -> CoreResult<*>) {
        viewModelScope.launch(coreDispatcher) {
            val result = operation()
            _state.update {
                UiState(
                    apiVersion = it.apiVersion,
                    objectCount = core.objectCount(),
                    canUndo = core.canUndo(),
                    canRedo = core.canRedo(),
                    message = describe(result),
                )
            }
        }
    }

    private fun describe(result: CoreResult<*>): String = when (result) {
        is CoreResult.Ok -> ""
        is CoreResult.Err -> "${result.code}: ${result.message}"
    }

    override fun onCleared() {
        core.close()
    }
}
