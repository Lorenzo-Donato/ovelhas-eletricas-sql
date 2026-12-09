package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Typeface
import android.util.TypedValue
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.view.animation.AlphaAnimation
import android.view.animation.Animation
import android.widget.Button
import android.widget.FrameLayout

// As duas setas da tela de cima: "▼ agora" (há texto abaixo, volta ao presente) e o ▼ que
// pisca quando a revelação para numa tela cheia. Quem decide quando aparecem é a Activity
// (TerminalFollow.showsMoreBelow) e a SceneReveal.
internal object ScreenArrows {
    fun now(context: Context, font: Typeface, dp: (Int) -> Int, onClick: () -> Unit): Button = Button(context).apply {
        text = "▼ agora"
        setTextColor(COLOR_LCD_BG)
        typeface = font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
        isAllCaps = false
        minHeight = dp(30)
        minimumHeight = dp(30)
        setPadding(dp(12), 0, dp(12), 0)
        background = roundedRect(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(15))
        visibility = View.GONE
        layoutParams = FrameLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, dp(30), Gravity.BOTTOM or Gravity.END)
            .apply { setMargins(0, 0, dp(10), dp(10)) }
        setOnClickListener { onClick() }
    }

    fun next(context: Context, font: Typeface, dp: (Int) -> Int, onClick: () -> Unit): Button = Button(context).apply {
        text = "▼"
        setTextColor(COLOR_PHOSPHOR)
        typeface = font
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 15f)
        minHeight = 0
        minimumHeight = 0
        setPadding(dp(14), 0, dp(14), 0)
        background = roundedRect(COLOR_LCD_BG, COLOR_PHOSPHOR, dp(15))
        visibility = View.GONE
        layoutParams = FrameLayout.LayoutParams(dp(56), dp(32), Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL)
            .apply { bottomMargin = dp(8) }
        setOnClickListener { onClick() }
        startAnimation(AlphaAnimation(1f, 0.25f).apply {
            duration = 520
            repeatMode = Animation.REVERSE
            repeatCount = Animation.INFINITE
        })
    }
}
