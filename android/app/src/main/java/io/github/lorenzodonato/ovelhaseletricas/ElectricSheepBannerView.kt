package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.os.Handler
import android.os.Looper
import android.view.View
import kotlin.math.abs
import kotlin.math.sin

/**
 * Faixa animada híbrida (Pixel Art + ondas/raios vetoriais) que acompanha o estado do jogo:
 * desenha uma ovelha elétrica em pixel art trotando e saltando sobre cercas neon sob estrelas
 * cintilantes, mudando paleta e ritmo conforme a cena (Menu, Mapa, SQL, Cronos, Devorador, Criativo).
 */
class ElectricSheepBannerView(context: Context) : View(context) {
    private val frameHandler = Handler(Looper.getMainLooper())
    private var running = false
    private var tick = 0

    var mode: TerminalContextParser.ScreenMode = TerminalContextParser.ScreenMode.GENERIC
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }

    private val bgPaint = Paint().apply { color = Color.parseColor("#070B12") }
    private val pixelPaint = Paint().apply { isAntiAlias = false; style = Paint.Style.FILL }
    private val wavePaint = Paint().apply {
        isAntiAlias = true
        style = Paint.Style.STROKE
        strokeWidth = 2.2f
    }
    private val fencePaint = Paint().apply {
        isAntiAlias = false
        style = Paint.Style.FILL
        color = Color.parseColor("#334155")
    }
    private val labelPaint = Paint().apply {
        isAntiAlias = true
        color = Color.parseColor("#64748B")
        textSize = resources.displayMetrics.density * 9.5f
    }
    private val wavePath = Path()

    // Sprite 11x7 da ovelha elétrica ('.' vazio, 'W' lã, 'H' cabeça, 'E' olho, 'Z' raio, 'L' perna)
    private val sheepFrameA = arrayOf(
        "..WWWWW....",
        ".WWZWWWHH..",
        "WWZZWWWWHE.",
        "WWWWWWWW...",
        ".WWWWWW....",
        "..L...L....",
        "..L...L....",
    )
    private val sheepFrameB = arrayOf(
        "..WWWWW....",
        ".WWZWWWHH..",
        "WWZZWWWWHE.",
        "WWWWWWWW...",
        ".WWWWWW....",
        ".L.....L...",
        "L.......L..",
    )

    private val ticker = object : Runnable {
        override fun run() {
            if (!running) return
            tick = (tick + 1) % 10000
            invalidate()
            val delay = if (mode == TerminalContextParser.ScreenMode.DEVOURER) 42L else 58L
            frameHandler.postDelayed(this, delay)
        }
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        startAnim()
    }

    override fun onDetachedFromWindow() {
        stopAnim()
        super.onDetachedFromWindow()
    }

    override fun onVisibilityChanged(changedView: View, visibility: Int) {
        super.onVisibilityChanged(changedView, visibility)
        if (visibility == VISIBLE && isAttachedToWindow) startAnim() else stopAnim()
    }

    private fun startAnim() {
        if (running) return
        running = true
        frameHandler.removeCallbacks(ticker)
        frameHandler.post(ticker)
    }

    private fun stopAnim() {
        running = false
        frameHandler.removeCallbacks(ticker)
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat()
        val h = height.toFloat()
        if (w <= 0f || h <= 0f) return

        canvas.drawRect(0f, 0f, w, h, bgPaint)

        val (primary, secondary, badge) = when (mode) {
            TerminalContextParser.ScreenMode.DEVOURER -> Triple(
                Color.parseColor("#F43F5E"),
                Color.parseColor("#C084FC"),
                "DEVORADOR",
            )
            TerminalContextParser.ScreenMode.CRONOS -> Triple(
                Color.parseColor("#38BDF8"),
                Color.parseColor("#2EF2A5"),
                "CRONOS A|B",
            )
            TerminalContextParser.ScreenMode.CREATIVE -> Triple(
                Color.parseColor("#FBBF24"),
                Color.parseColor("#2EF2A5"),
                "PASTO LIVRE",
            )
            TerminalContextParser.ScreenMode.SQL -> Triple(
                Color.parseColor("#2EF2A5"),
                Color.parseColor("#38BDF8"),
                "SQL REAL",
            )
            TerminalContextParser.ScreenMode.MAP -> Triple(
                Color.parseColor("#38BDF8"),
                Color.parseColor("#FBBF24"),
                "MAPA",
            )
            else -> Triple(
                Color.parseColor("#2EF2A5"),
                Color.parseColor("#38BDF8"),
                "PG 17",
            )
        }

        // 1. Estrelas pixeladas cintilantes no céu noturno
        val starPx = (resources.displayMetrics.density * 2.0f).coerceAtLeast(2f)
        for (i in 0 until 14) {
            val sx = ((i * 73 + 19) % 100) / 100f * w
            val sy = ((i * 37 + 11) % 52) / 100f * h + starPx
            val twinkle = ((tick / 4 + i * 3) % 7)
            pixelPaint.color = if (twinkle < 2) secondary else primary
            pixelPaint.alpha = if (twinkle == 0) 220 else if (twinkle < 3) 125 else 55
            canvas.drawRect(sx, sy, sx + starPx, sy + starPx, pixelPaint)
        }
        pixelPaint.alpha = 255

        // 2. Onda elétrica vetorial (pulso de sinal do Farol)
        wavePath.reset()
        val baseY = h * 0.78f
        val amp = h * 0.12f
        val phase = tick * 0.22
        val step = (w / 42f).coerceAtLeast(6f)
        var x = 0f
        var first = true
        while (x <= w) {
            val y = baseY + (sin(x * 0.045 + phase) * amp).toFloat()
            if (first) {
                wavePath.moveTo(x, y)
                first = false
            } else {
                wavePath.lineTo(x, y)
            }
            x += step
        }
        wavePaint.color = primary
        wavePaint.alpha = 110
        canvas.drawPath(wavePath, wavePaint)

        // Segunda onda sincronizada em Cronos (Sessões A e B)
        if (mode == TerminalContextParser.ScreenMode.CRONOS) {
            wavePath.reset()
            x = 0f
            first = true
            while (x <= w) {
                val y = baseY + (sin(x * 0.045 - phase * 1.1) * amp).toFloat()
                if (first) {
                    wavePath.moveTo(x, y)
                    first = false
                } else {
                    wavePath.lineTo(x, y)
                }
                x += step
            }
            wavePaint.color = secondary
            wavePaint.alpha = 120
            canvas.drawPath(wavePath, wavePaint)
        }

        // 3. Cerca elétrica neon fixa no meio do campo
        val px = (h / 11.5f).coerceIn(2.5f, 5.2f)
        val fenceX = w * 0.52f
        val groundY = h - px * 1.4f
        fencePaint.color = Color.parseColor("#475569")
        canvas.drawRect(fenceX, groundY - px * 3.8f, fenceX + px, groundY, fencePaint)
        canvas.drawRect(fenceX + px * 3f, groundY - px * 3.8f, fenceX + px * 4f, groundY, fencePaint)
        fencePaint.color = secondary
        canvas.drawRect(fenceX - px * 0.5f, groundY - px * 3.0f, fenceX + px * 4.5f, groundY - px * 2.2f, fencePaint)
        canvas.drawRect(fenceX - px * 0.5f, groundY - px * 1.5f, fenceX + px * 4.5f, groundY - px * 0.8f, fencePaint)

        // 4. Ovelha elétrica em pixel art trotando e saltando sobre a cerca
        val cyclePx = w + px * 22f
        val speed = if (mode == TerminalContextParser.ScreenMode.DEVOURER) px * 1.15f else px * 0.72f
        val sheepX = ((tick * speed) % cyclePx) - px * 11f
        val distToFence = abs((sheepX + px * 5.5f) - (fenceX + px * 2f))
        val jumpZone = px * 11f
        val jumpLift = if (distToFence < jumpZone) {
            val t = 1f - (distToFence / jumpZone)
            (sin(t * Math.PI * 0.5) * px * 4.8).toFloat()
        } else {
            if ((tick / 4) % 2 == 0) px * 0.45f else 0f
        }
        val sheepY = groundY - px * 7f - jumpLift
        val sprite = if (jumpLift > px * 1.2f || (tick / 4) % 2 == 0) sheepFrameB else sheepFrameA

        for (r in sprite.indices) {
            val row = sprite[r]
            for (c in row.indices) {
                val ch = row[c]
                if (ch == '.') continue
                pixelPaint.color = when (ch) {
                    'W' -> Color.parseColor("#E2E8F0")
                    'Z' -> if ((tick / 3) % 2 == 0) Color.parseColor("#FBBF24") else primary
                    'H' -> secondary
                    'E' -> Color.parseColor("#090D14")
                    'L' -> Color.parseColor("#94A3B8")
                    else -> primary
                }
                val rx = sheepX + c * px
                val ry = sheepY + r * px
                canvas.drawRect(rx, ry, rx + px + 0.5f, ry + px + 0.5f, pixelPaint)
            }
        }

        // Faíscas elétricas atrás da ovelha durante o salto
        if (jumpLift > px * 1.0f) {
            pixelPaint.color = primary
            canvas.drawRect(sheepX - px * 2f, sheepY + px * 4f, sheepX - px, sheepY + px * 5f, pixelPaint)
            pixelPaint.color = Color.parseColor("#FBBF24")
            canvas.drawRect(sheepX - px * 3.8f, sheepY + px * 2.5f, sheepX - px * 2.8f, sheepY + px * 3.5f, pixelPaint)
        }

        // Etiqueta discreta do modo no canto direito
        val labelWidth = labelPaint.measureText(badge)
        canvas.drawText(badge, w - labelWidth - px * 2.5f, h * 0.42f, labelPaint)
    }
}
