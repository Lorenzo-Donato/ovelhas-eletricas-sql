package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.view.GestureDetector
import android.view.MotionEvent
import android.view.View
import kotlin.math.abs

// Gesto horizontal no terminal para folhear cenas: para a esquerda avança, para a direita
// volta. O toque continua chegando ao ScrollView, então rolar e selecionar texto seguem iguais.
internal class SceneSwipe(
    context: Context,
    private val ativo: () -> Boolean,
    private val avancar: () -> Unit,
    private val voltar: () -> Unit,
) : View.OnTouchListener {
    private val minDistancePx = 72f * context.resources.displayMetrics.density

    private val detector = GestureDetector(context, object : GestureDetector.SimpleOnGestureListener() {
        override fun onDown(e: MotionEvent): Boolean = true

        override fun onFling(e1: MotionEvent?, e2: MotionEvent, velocityX: Float, velocityY: Float): Boolean {
            val inicio = e1 ?: return false
            val dx = e2.x - inicio.x
            val dy = e2.y - inicio.y
            if (!ativo() || abs(dx) < minDistancePx || abs(dx) < abs(dy) * 1.5f) return false
            if (dx < 0) avancar() else voltar()
            return true
        }
    })

    override fun onTouch(v: View?, event: MotionEvent): Boolean {
        detector.onTouchEvent(event)
        return false
    }
}
