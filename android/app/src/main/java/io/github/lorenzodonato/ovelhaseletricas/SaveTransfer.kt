package io.github.lorenzodonato.ovelhaseletricas

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.widget.Toast
import java.io.File

// Exportação e importação do backup das jornadas pelo seletor de arquivos do Android.
// A Activity só fornece o Host: onde fica o save, os executores e como parar e reiniciar o jogo.
internal class SaveTransfer(private val activity: Activity, private val host: Host) {
    interface Host {
        val saveDir: File
        val isDestroyed: Boolean
        fun runIo(task: () -> Unit)
        fun runLifecycle(task: () -> Unit)
        fun postUi(task: () -> Unit)
        fun engineValidator(): JourneyBackup.ContentValidator
        fun stopGameForSwap()
        fun restartGame()
    }

    @Suppress("DEPRECATION")
    fun launchExport() {
        if (!JourneyBackup.hasBackupableData(host.saveDir)) {
            toast("Nenhuma jornada ou desafio encontrado ainda para exportar.")
            return
        }
        val intent = Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "application/zip"
            putExtra(Intent.EXTRA_TITLE, "ovelhas-jornadas-backup.zip")
        }
        runCatching {
            activity.startActivityForResult(intent, REQ_EXPORT_SAVE)
        }.onFailure {
            toast("Não foi possível abrir o seletor de arquivos.")
        }
    }

    @Suppress("DEPRECATION")
    fun launchImport() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
        }
        runCatching {
            activity.startActivityForResult(intent, REQ_IMPORT_SAVE)
        }.onFailure {
            toast("Não foi possível abrir o seletor de arquivos.")
        }
    }

    fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        if (resultCode != Activity.RESULT_OK) return
        val uri: Uri = data?.data ?: return
        when (requestCode) {
            REQ_EXPORT_SAVE -> export(uri)
            REQ_IMPORT_SAVE -> import(uri)
        }
    }

    private fun export(uri: Uri) {
        val saveDir = host.saveDir
        host.runIo {
            val result = runCatching {
                activity.contentResolver.openOutputStream(uri, "wt")?.use { out ->
                    JourneyBackup.exportToZip(saveDir, out)
                } ?: throw IllegalStateException("Destino inacessível.")
            }
            host.postUi {
                if (host.isDestroyed) return@postUi
                if (result.isSuccess) {
                    val count = result.getOrDefault(0)
                    toast("Backup completo exportado ($count arquivo(s): jornadas, idioma e desafios).")
                } else {
                    toast("Falha ao exportar backup: ${result.exceptionOrNull()?.message}")
                }
            }
        }
    }

    private fun import(uri: Uri) {
        val saveDir = host.saveDir
        host.runLifecycle {
            if (host.isDestroyed) return@runLifecycle
            var gameStopped = false
            val result = runCatching {
                val validator = host.engineValidator()
                activity.contentResolver.openInputStream(uri)?.use { input ->
                    val imported = JourneyBackup.importFromStream(
                        saveDir = saveDir,
                        input = input,
                        validator = validator,
                        beforeSwap = {
                            host.stopGameForSwap()
                            gameStopped = true
                        },
                    )
                    PtyBridge.nativeChmod(saveDir.absolutePath, 0b111_000_000)
                    imported
                } ?: throw IllegalStateException("Arquivo inacessível.")
            }
            host.postUi {
                if (host.isDestroyed) return@postUi
                if (result.isSuccess) {
                    val info = result.getOrThrow()
                    val msg = if (info.isFullArchive) {
                        "Backup completo validado e importado (${info.fileCount} arquivo(s))! Reiniciando…"
                    } else {
                        "Save validado e importado! Reiniciando a sessão…"
                    }
                    toast(msg)
                    host.restartGame()
                } else {
                    toast("Backup rejeitado (seus dados originais foram preservados): ${result.exceptionOrNull()?.message}")
                    if (gameStopped) {
                        host.restartGame()
                    }
                }
            }
        }
    }

    private fun toast(message: String) {
        Toast.makeText(activity, message, Toast.LENGTH_LONG).show()
    }

    private companion object {
        const val REQ_EXPORT_SAVE = 4101
        const val REQ_IMPORT_SAVE = 4102
    }
}
