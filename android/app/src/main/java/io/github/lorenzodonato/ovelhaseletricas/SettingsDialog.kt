package io.github.lorenzodonato.ovelhaseletricas

import android.app.Activity
import android.app.AlertDialog
import android.graphics.Typeface
import android.util.TypedValue
import android.widget.CheckBox
import android.widget.LinearLayout
import android.widget.RadioButton
import android.widget.RadioGroup
import android.widget.ScrollView
import android.widget.TextView

// Ajustes da interface do celular: tamanho dos botões, nível de assistência da bancada,
// teclado numérico automático e fechamento automático de parênteses e aspas.
internal class SettingsDialog(
    private val activity: Activity,
    private val font: Typeface,
    private val dp: (Int) -> Int,
) {
    fun show(current: UiSettings, english: Boolean, onSave: (UiSettings) -> Unit) {
        val body = LinearLayout(activity).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(8), dp(20), dp(4))
        }
        body.addView(section(if (english) "Button size" else "Tamanho dos botões"))
        val touchGroup = radios(TouchSize.entries.map { it.label(english) }, TouchSize.entries.indexOf(current.touch))
        body.addView(touchGroup)

        body.addView(section(if (english) "Bench assistance" else "Assistência da bancada"))
        val assistGroup = radios(AssistLevel.entries.map { it.label(english) }, AssistLevel.entries.indexOf(current.assist))
        body.addView(assistGroup)

        body.addView(section(if (english) "Typing" else "Digitação"))
        val numPad = check(
            if (english) "Open the number pad automatically (after >, LIMIT…)" else "Abrir o teclado numérico sozinho (depois de >, LIMIT…)",
            current.autoNumPad,
        )
        val pair = check(
            if (english) "Close ( and ' automatically" else "Fechar ( e ' automaticamente",
            current.autoPair,
        )
        val panel = check(
            if (english) "Show the formatted query under the scene" else "Mostrar a consulta formatada embaixo da cena",
            current.queryPanel,
        )
        body.addView(numPad)
        body.addView(pair)
        body.addView(panel)

        AlertDialog.Builder(activity)
            .setTitle(if (english) "Settings" else "Ajustes")
            .setView(ScrollView(activity).apply { addView(body) })
            .setPositiveButton(if (english) "Save" else "Salvar") { _, _ ->
                onSave(
                    UiSettings(
                        touch = TouchSize.entries[selected(touchGroup)],
                        autoNumPad = numPad.isChecked,
                        assist = AssistLevel.entries[selected(assistGroup)],
                        autoPair = pair.isChecked,
                        queryPanel = panel.isChecked,
                    ),
                )
            }
            .setNegativeButton(R.string.cancel, null)
            .show()
    }

    private fun section(title: String) = TextView(activity).apply {
        text = title
        typeface = font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        setPadding(0, dp(12), 0, dp(2))
    }

    private fun radios(labels: List<String>, checked: Int) = RadioGroup(activity).apply {
        orientation = RadioGroup.VERTICAL
        labels.forEachIndexed { i, label ->
            addView(RadioButton(activity).apply {
                id = i + 1
                text = label
                minHeight = dp(44)
            })
        }
        check(checked.coerceAtLeast(0) + 1)
    }

    private fun selected(group: RadioGroup): Int = (group.checkedRadioButtonId - 1).coerceAtLeast(0)

    private fun check(label: String, value: Boolean) = CheckBox(activity).apply {
        text = label
        isChecked = value
        minHeight = dp(44)
    }
}
