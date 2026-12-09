package io.github.lorenzodonato.ovelhaseletricas

import android.app.Activity
import android.app.AlertDialog
import android.graphics.Typeface
import android.text.InputType
import android.util.TypedValue
import android.view.Gravity
import android.widget.EditText

// Folha "Comandos da tela atual" e editor SQL multilinha, fora da Activity.
internal class CommandSheet(
    private val activity: Activity,
    private val mono: Typeface,
    private val host: Host,
) {
    interface Host {
        fun send(line: String)
        fun currentInput(): String
        fun setInput(text: String)
        fun remember(sql: String)
        fun exportSave()
        fun importSave()
    }

    fun showCommands(mode: TerminalContextParser.ScreenMode) {
        val allEntries = CommandCatalog.entries(mode) + listOf(
            ACTION_MULTILINE_EDITOR to "Abrir editor SQL expandido (multilinha)",
            ACTION_EXPORT_SAVE to "Exportar backup completo das jornadas (.zip)",
            ACTION_IMPORT_SAVE to "Importar backup (.zip ou .ovelhas-save)",
        )
        val labels = allEntries.map { (cmd, desc) ->
            when (cmd) {
                ACTION_MULTILINE_EDITOR -> "⤢ Editor SQL  —  $desc"
                ACTION_EXPORT_SAVE -> "💾 Exportar backup  —  $desc"
                ACTION_IMPORT_SAVE -> "📂 Importar backup  —  $desc"
                else -> "$cmd  —  $desc"
            }
        }.toTypedArray()
        AlertDialog.Builder(activity)
            .setTitle("Comandos da tela atual")
            .setItems(labels) { _, which ->
                when (val cmd = allEntries[which].first) {
                    ACTION_MULTILINE_EDITOR -> showEditor()
                    ACTION_EXPORT_SAVE -> host.exportSave()
                    ACTION_IMPORT_SAVE -> host.importSave()
                    else -> host.send(cmd)
                }
            }
            .setNegativeButton(R.string.cancel, null)
            .show()
    }

    fun showEditor() {
        val pad = dp(12)
        val editor = EditText(activity).apply {
            setText(host.currentInput())
            setSelection(text.length)
            typeface = mono
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            setTextColor(COLOR_TEXT_BRIGHT)
            setHintTextColor(COLOR_MUTED)
            hint = "Escreva SQL multilinha (termine com ; para enviar no modo auto)..."
            setBackgroundColor(COLOR_LCD_BG)
            setPadding(pad, pad, pad, pad)
            gravity = Gravity.TOP or Gravity.START
            minLines = 7
            maxLines = 14
            isVerticalScrollBarEnabled = true
            inputType = InputType.TYPE_CLASS_TEXT or
                InputType.TYPE_TEXT_FLAG_MULTI_LINE or
                InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
        }
        AlertDialog.Builder(activity)
            .setTitle("Editor SQL multilinha")
            .setView(editor)
            .setPositiveButton("Enviar") { _, _ ->
                val sql = JourneyBackup.normalizeTerminalSql(editor.text?.toString().orEmpty())
                host.setInput("")
                if (sql.isNotBlank()) host.remember(sql)
                host.send(sql)
            }
            .setNeutralButton("Aplicar no campo") { _, _ ->
                host.setInput(JourneyBackup.normalizeTerminalSql(editor.text?.toString().orEmpty()))
            }
            .setNegativeButton(R.string.cancel, null)
            .show()
    }

    private fun dp(value: Int): Int =
        TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value.toFloat(), activity.resources.displayMetrics).toInt()

    private companion object {
        const val ACTION_MULTILINE_EDITOR = "__action_multiline_editor__"
        const val ACTION_EXPORT_SAVE = "__action_export_save__"
        const val ACTION_IMPORT_SAVE = "__action_import_save__"
    }
}
