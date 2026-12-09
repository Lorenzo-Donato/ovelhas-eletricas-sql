package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.Button
import android.widget.LinearLayout

internal fun roundedRect(fill: Int, stroke: Int, radiusPx: Int, strokePx: Int = 1): GradientDrawable =
    GradientDrawable().apply {
        shape = GradientDrawable.RECTANGLE
        setColor(fill)
        setStroke(strokePx, stroke)
        cornerRadius = radiusPx.toFloat()
    }

// Fileiras de chips que quebram linha sozinhas (nunca rolam na horizontal), usadas pelo
// deck de contexto e pela bancada tátil.
internal class ChipRows(private val ctx: Context, private val font: Typeface, private val dp: (Int) -> Int) {
    fun populate(container: LinearLayout, chips: List<ChipSpec>, widthPx: Int, heightDp: Int, maxRows: Int = Int.MAX_VALUE, onChip: (ChipSpec) -> Unit) {
        val maxRowWidthPx = (widthPx - dp(16)).coerceAtLeast(200)
        var currentRow = newRow()
        var usedWidth = 0
        container.addView(currentRow)
        for (spec in chips) {
            val btn = chip(spec, heightDp, onChip)
            btn.measure(
                View.MeasureSpec.makeMeasureSpec(maxRowWidthPx, View.MeasureSpec.AT_MOST),
                View.MeasureSpec.makeMeasureSpec(dp(Touch.h(heightDp)), View.MeasureSpec.EXACTLY),
            )
            val needed = btn.measuredWidth + dp(5)
            if (usedWidth > 0 && usedWidth + needed > maxRowWidthPx) {
                if (container.childCount >= maxRows) return
                currentRow = newRow()
                container.addView(currentRow)
                usedWidth = 0
            }
            currentRow.addView(btn)
            usedWidth += needed
        }
    }

    private fun newRow(): LinearLayout = LinearLayout(ctx).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT,
        ).apply { bottomMargin = dp(4) }
    }

    fun chip(spec: ChipSpec, heightDp: Int, onChip: (ChipSpec) -> Unit): Button = Button(ctx).apply {
        text = spec.label
        setTextColor(spec.accentColor)
        typeface = font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, Touch.sp(11f))
        isAllCaps = false
        minWidth = dp(32)
        minimumWidth = dp(32)
        minHeight = dp(Touch.h(heightDp))
        minimumHeight = dp(Touch.h(heightDp))
        setPadding(dp(8), 0, dp(8), 0)
        background = roundedRect(COLOR_CHIP_BG, spec.accentColor, dp(7))
        layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, dp(Touch.h(heightDp))).apply {
            marginEnd = dp(5)
        }
        setOnClickListener { onChip(spec) }
    }
}
