package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Typeface
import android.os.Handler
import android.os.Looper
import android.view.MotionEvent
import android.view.View

/**
 * Tabuleiro tátil do Mapa da Vigília, a "tela de baixo" do console: seis distritos em linhas,
 * três salas por linha, a Oito em pixel art na sala selecionada e o chefe de cada distrito
 * no fim da linha. Um toque seleciona a sala (ir X); tocar de novo na sala selecionada entra (e).
 * O estado vem do mapa que o próprio motor desenhou no terminal: nada aqui decide progresso.
 */
internal class MapBoardView(
    context: Context,
    private val sprites: SpriteBank,
    private val mono: Typeface,
    private val onCommand: (String) -> Unit,
) : View(context) {
    var board: TerminalContextParser.MapBoard? = null
        set(value) {
            field = value
            invalidate()
        }

    private val density = resources.displayMetrics.density
    private val handler = Handler(Looper.getMainLooper())
    private var tick = 0
    private var running = false
    private val tile = RectF()
    private val fill = Paint(Paint.ANTI_ALIAS_FLAG)
    private val stroke = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        style = Paint.Style.STROKE
        strokeWidth = density * 1.2f
    }
    private val label = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        typeface = mono
        textAlign = Paint.Align.CENTER
    }
    private val path = Paint(Paint.ANTI_ALIAS_FLAG).apply {
        color = Color.parseColor("#334155")
        strokeWidth = density * 2f
    }

    private val ticker = object : Runnable {
        override fun run() {
            if (!running) return
            tick += 1
            invalidate()
            handler.postDelayed(this, 120L)
        }
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        running = true
        handler.post(ticker)
    }

    override fun onDetachedFromWindow() {
        running = false
        handler.removeCallbacks(ticker)
        super.onDetachedFromWindow()
    }

    private fun geometry(): Triple<Float, Float, Float> {
        val rows = 6
        val cellH = height / rows.toFloat()
        val bossW = cellH * 1.1f
        val cellW = (width - bossW) / 3f
        return Triple(cellW, cellH, bossW)
    }

    override fun onDraw(canvas: Canvas) {
        val b = board ?: return
        val (cellW, cellH, _) = geometry()
        label.textSize = (cellH * 0.34f).coerceIn(density * 9f, density * 14f)
        for ((r, row) in b.rows.withIndex()) {
            drawTrails(canvas, r, r < b.rows.size - 1, cellW, cellH)
            for ((c, room) in row.rooms.withIndex()) {
                tile.set(c * cellW + pad, r * cellH + pad, (c + 1) * cellW - pad, (r + 1) * cellH - pad)
                drawRoom(canvas, room.first, room.second)
            }
            drawBoss(canvas, r, row.boss, cellW, cellH)
        }
    }

    private val pad get() = density * 3f

    // Trilha de terra entre as salas e entre os distritos.
    private fun drawTrails(canvas: Canvas, r: Int, hasNext: Boolean, cellW: Float, cellH: Float) {
        val cy = r * cellH + cellH / 2f
        canvas.drawLine(cellW * 0.5f, cy, cellW * 2.5f, cy, path)
        if (!hasNext) return
        for (c in 0 until 3) {
            val cx = c * cellW + cellW / 2f
            canvas.drawLine(cx, cy, cx, cy + cellH, path)
        }
    }

    private fun roomColors(mark: Char): Pair<Int, Int> = when (mark) {
        '@' -> Color.parseColor("#0E3B4A") to Color.parseColor("#38BDF8")
        '+' -> Color.parseColor("#0F2E22") to Color.parseColor("#2EF2A5")
        '>' -> Color.parseColor("#3A2E0A") to Color.parseColor("#FBBF24")
        else -> Color.parseColor("#111827") to Color.parseColor("#334155")
    }

    private fun drawRoom(canvas: Canvas, letter: Char, mark: Char) {
        val (bg, border) = roomColors(mark)
        fill.color = bg
        canvas.drawRoundRect(tile, density * 6f, density * 6f, fill)
        stroke.color = border
        stroke.alpha = if (mark == '@') 120 + (tick % 8) * 16 else 255
        canvas.drawRoundRect(tile, density * 6f, density * 6f, stroke)
        label.color = border
        val text = when (mark) {
            '+' -> "$letter ✓"
            '#' -> "$letter 🔒"
            else -> "$letter"
        }
        if (mark != '@') {
            canvas.drawText(text, tile.centerX(), tile.centerY() + label.textSize / 3f, label)
            return
        }
        // A Oito anda no lugar dentro da sala selecionada.
        val sheep = RectF(tile.left, tile.top + pad, tile.left + tile.height() * 1.15f, tile.bottom - pad)
        sprites.draw(canvas, if ((tick / 16) % 2 == 0) "sheep-east" else "sheep-west", tick, sheep)
        label.textAlign = Paint.Align.RIGHT
        canvas.drawText(text, tile.right - pad * 2, tile.centerY() + label.textSize / 3f, label)
        label.textAlign = Paint.Align.CENTER
    }

    // Chefe do distrito no fim da linha: apagado até ser vencido, piscando quando liberado.
    private fun drawBoss(canvas: Canvas, r: Int, state: TerminalContextParser.BossState, cellW: Float, cellH: Float) {
        val boss = SpriteBank.districtBosses.getOrNull(r) ?: return
        val box = RectF(3 * cellW + pad, r * cellH + pad / 2, width - pad, (r + 1) * cellH - pad / 2)
        val alpha = when (state) {
            TerminalContextParser.BossState.DEFEATED -> 110
            TerminalContextParser.BossState.OPEN -> if ((tick / 4) % 2 == 0) 255 else 200
            TerminalContextParser.BossState.BLOCKED -> 170
            TerminalContextParser.BossState.NONE -> 150
        }
        sprites.draw(canvas, boss, tick, box, alpha)
        if (state == TerminalContextParser.BossState.DEFEATED) {
            label.color = Color.parseColor("#2EF2A5")
            canvas.drawText("✓", box.right - label.textSize / 2, box.top + label.textSize, label)
        }
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        val b = board ?: return false
        if (event.action == MotionEvent.ACTION_DOWN) return true
        if (event.action != MotionEvent.ACTION_UP) return false
        val (cellW, cellH, _) = geometry()
        val r = (event.y / cellH).toInt()
        val c = (event.x / cellW).toInt()
        val row = b.rows.getOrNull(r) ?: return false
        if (c >= 3) {
            // O chefe abre pelo distrito selecionado; nos outros, o toque não faz nada.
            if (row.rooms.any { it.second == '@' }) {
                onCommand(if (row.boss == TerminalContextParser.BossState.BLOCKED) "lobo" else "chefe")
            }
            return true
        }
        val (letter, mark) = row.rooms.getOrNull(c) ?: return false
        when {
            mark == '@' -> onCommand("e")
            mark == '#' -> return true
            else -> onCommand("ir $letter")
        }
        performClick()
        return true
    }

    override fun performClick(): Boolean {
        super.performClick()
        return true
    }
}
