package com.autocraft.app

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import androidx.lifecycle.viewmodel.compose.viewModel

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            MaterialTheme {
                Surface(modifier = Modifier.fillMaxSize()) {
                    AutocraftScreen()
                }
            }
        }
    }
}

@Composable
private fun AutocraftScreen(viewModel: CoreViewModel = viewModel()) {
    val state by viewModel.state.collectAsState()
    Column(
        modifier = Modifier
            .fillMaxSize()
            .safeDrawingPadding()
            .padding(24.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Text(stringResource(R.string.title), style = MaterialTheme.typography.headlineSmall)
        Text(stringResource(R.string.api_version, state.apiVersion))
        Text(stringResource(R.string.object_count, state.objectCount))
        if (state.message.isNotEmpty()) {
            Text(state.message, color = MaterialTheme.colorScheme.error)
        }
        Button(onClick = viewModel::addCube) {
            Text(stringResource(R.string.add_cube))
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = viewModel::undo, enabled = state.canUndo) {
                Text(stringResource(R.string.undo))
            }
            OutlinedButton(onClick = viewModel::redo, enabled = state.canRedo) {
                Text(stringResource(R.string.redo))
            }
        }
    }
}
