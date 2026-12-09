package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Canvas
import android.os.SystemClock
import android.view.View
import android.widget.ScrollView
import android.widget.TextView

// Velocidade da revelação do texto, como a opção "velocidade do texto" dos RPGs de DS.
// NORMAL revela linha a linha e para a cada tela cheia com ▼ (Pokémon, Ace Attorney);
// RÁPIDA só desliza sem paradas; INSTANTÂNEA é o comportamento antigo (salta para o fim).
internal enum class RevealSpeed(val linesPerSecond: Float, val pauses: Boolean, val icon: String) {
    NORMAL(26f, true, "▶"),
    FAST(90f, false, "▶▶"),
    INSTANT(0f, false, "⏭");

    fun next(): RevealSpeed = entries[(ordinal + 1) % entries.size]

    companion object {
        fun of(name: String?): RevealSpeed = entries.firstOrNull { it.name == name } ?: NORMAL
    }
}

// Regras puras da revelação, testáveis na JVM.
internal object RevealPlan {
    private const val TAIL_CHARS = 160

    // Onde começa o texto novo: o fim do texto antigo reencontrado no novo. Procura de trás
    // para a frente a partir da posição antiga (o buffer só cresce no fim ou perde linhas no
    // começo), para não confundir com um prompt igual impresso depois. -1 = não achou (o texto
    // foi requebrado por mudança de largura): aí não há o que revelar.
    fun anchorOffset(old: CharSequence, new: CharSequence): Int {
        if (old.isEmpty()) return 0
        val tail = old.subSequence((old.length - TAIL_CHARS).coerceAtLeast(0), old.length).toString()
        val oldTailStart = old.length - tail.length
        val found = new.toString().lastIndexOf(tail, startIndex = oldTailStart)
        return if (found < 0) -1 else found + tail.length
    }

    // Texto novo pequeno (menos de 40% da tela) não merece animação: a tela só acompanha o fim.
    fun deservesReveal(newPx: Int, viewportPx: Int, speed: RevealSpeed): Boolean =
        speed != RevealSpeed.INSTANT && viewportPx > 0 && newPx * 10 >= viewportPx * 4

    // Mantém à vista duas linhas de contexto acima do texto novo e acompanha a linha revelada
    // quando ela chega ao pé da tela, como os créditos de um filme.
    fun scrollFor(revealBottom: Int, anchorTop: Int, viewport: Int, content: Int, line: Int): Int {
        val maxScroll = (content - viewport).coerceAtLeast(0)
        val follow = revealBottom - viewport + line
        return maxOf(anchorTop - 2 * line, follow).coerceIn(0, maxScroll)
    }

    // Uma "página" acaba quando o texto revelado desde a última parada enche a tela.
    fun pageLimit(pageTop: Int, viewport: Int, line: Int): Int = pageTop + (viewport - 2 * line).coerceAtLeast(line)

    // Só vale parar com ▼ se ainda faltar mais que duas linhas: o resto aparece direto.
    fun shouldPause(limit: Int, content: Int, line: Int): Boolean = content - limit > 2 * line
}

// TextView que só desenha até a linha revelada: o layout fica parado (nada pula) e o
// texto novo aparece de cima para baixo.
internal class RevealTextView(context: Context) : TextView(context) {
    var revealBottom: Int = Int.MAX_VALUE
        set(value) {
            field = value
            invalidate()
        }

    override fun onDraw(canvas: Canvas) {
        if (revealBottom >= height) {
            super.onDraw(canvas)
            return
        }
        canvas.save()
        canvas.clipRect(0, 0, width, revealBottom)
        super.onDraw(canvas)
        canvas.restore()
    }
}

// Conduz a revelação: decide se o texto novo merece animação, rola junto e para a cada
// tela cheia esperando um toque (o botão ▼). Toque na cena: completa a página; um novo
// comando ou deslizar o dedo: mostra tudo de uma vez.
internal class SceneReveal(
    private val text: RevealTextView,
    private val scroll: ScrollView,
    private val continueButton: View,
) {
    var speed: RevealSpeed = RevealSpeed.NORMAL
    var active: Boolean = false
        private set

    private var anchorTop = 0
    private var pageTop = 0
    private var revealed = 0f
    private var paused = false
    private var lastFrame = 0L

    private val lineHeight: Int get() = text.lineHeight.coerceAtLeast(1)
    private val target: Int get() = text.height

    private val frame = object : Runnable {
        override fun run() = step()
    }

    // Chamado depois do layout do texto novo. `sceneCleared`: o jogo limpou a tela (cena nova),
    // então tudo é novo. Devolve true se assumiu a rolagem da tela.
    fun onContentChanged(old: CharSequence, new: CharSequence, sceneCleared: Boolean): Boolean {
        val layout = text.layout ?: return false
        if (active && !sceneCleared) return true
        finish(toEnd = false)
        val found = if (sceneCleared) 0 else RevealPlan.anchorOffset(old, new)
        if (found < 0 || found >= new.length) return false
        val anchor = found
        val top = text.paddingTop + layout.getLineTop(layout.getLineForOffset(anchor))
        if (!RevealPlan.deservesReveal(target - top, scroll.height, speed)) return false
        start(top)
        return true
    }

    private fun start(top: Int) {
        active = true
        paused = false
        anchorTop = top
        pageTop = top
        revealed = top.toFloat()
        text.revealBottom = top
        lastFrame = SystemClock.uptimeMillis()
        scroll.scrollTo(0, RevealPlan.scrollFor(top, anchorTop, scroll.height, target, lineHeight))
        text.postOnAnimation(frame)
    }

    private fun step() {
        if (!active || paused) return
        val now = SystemClock.uptimeMillis()
        val dt = (now - lastFrame).coerceIn(0L, 64L)
        lastFrame = now
        revealed += speed.linesPerSecond * lineHeight * dt / 1000f
        val limit = if (speed.pauses) RevealPlan.pageLimit(pageTop, scroll.height, lineHeight) else Int.MAX_VALUE
        when {
            revealed >= target -> finish()
            revealed >= limit && RevealPlan.shouldPause(limit, target, lineHeight) -> pause(limit)
            else -> show(revealed.toInt())
        }
        if (active && !paused) text.postOnAnimation(frame)
    }

    private fun show(bottom: Int) {
        text.revealBottom = bottom
        scroll.scrollTo(0, RevealPlan.scrollFor(bottom, anchorTop, scroll.height, target, lineHeight))
    }

    private fun pause(at: Int) {
        paused = true
        show(at)
        continueButton.visibility = View.VISIBLE
    }

    // Arrastar a cena para baixo durante a revelação mostra tudo, mesmo já no pé da tela
    // (onde o arrasto não gera rolagem e o ▼ ficaria parado).
    fun onDrag() {
        if (active) finish(toEnd = false)
    }

    // Toque na cena: se parada, segue para a próxima página; se andando, completa a página.
    fun onTap(): Boolean {
        if (!active) return false
        if (paused) {
            paused = false
            pageTop = revealed.toInt()
            continueButton.visibility = View.GONE
            lastFrame = SystemClock.uptimeMillis()
            text.postOnAnimation(frame)
        } else if (!speed.pauses) {
            finish()
        } else {
            revealed = RevealPlan.pageLimit(pageTop, scroll.height, lineHeight).toFloat().coerceAtMost(target.toFloat())
        }
        return true
    }

    // Mostra todo o texto. Com `toEnd`, a tela salta para o fim (novo comando do jogador).
    fun finish(toEnd: Boolean = true) {
        if (!active) return
        active = false
        paused = false
        text.removeCallbacks(frame)
        text.revealBottom = Int.MAX_VALUE
        continueButton.visibility = View.GONE
        if (toEnd) scroll.scrollTo(0, (target - scroll.height).coerceAtLeast(0))
    }
}
