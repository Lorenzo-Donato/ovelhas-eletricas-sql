package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import android.graphics.Typeface
import android.os.Handler
import android.os.Looper
import android.view.View
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.sin

/**
 * Visor portátil estilo Tamagotchi / PocketStation / Nintendo DS:
 * - Mostra o céu noturno pixelado com lua crescente, estrelas cintilantes, o Farol dos Sonhos
 *   girando seu feixe de luz, onda elétrica de sinal, cerca neon e Oito (ovelha elétrica em
 *   pixel art) com expressões reativas ao jogo (IDLE, HAPPY, THINKING, ALERT).
 * - Toque no visor faz Oito dar um pulo comemorativo com faíscas elétricas!
 * - Exibe um mini HUD portátil (sala/modo atual, progresso e sinal do PostgreSQL 17 offline).
 */
class ElectricSheepBannerView(context: Context, private val sprites: SpriteBank? = null) : View(context) {
    // Chefe ou entidade em cena (assets/sprites). Quando há um, ele ocupa o lugar do Farol.
    var portrait: String? = null
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }
    private val spriteBox = RectF()

    private val frameHandler = Handler(Looper.getMainLooper())
    private var running = false
    private var tick = 0
    private var tapBounceTicks = 0

    var mode: TerminalContextParser.ScreenMode = TerminalContextParser.ScreenMode.GENERIC
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }

    var mood: TerminalContextParser.SheepMood = TerminalContextParser.SheepMood.IDLE
        set(value) {
            if (field != value) {
                field = value
                if (value == TerminalContextParser.SheepMood.HAPPY) {
                    tapBounceTicks = 28
                }
                invalidate()
            }
        }

    var roomBadge: String = "ESTAÇÃO"
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }

    var progressBadge: String = ""
        set(value) {
            if (field != value) {
                field = value
                invalidate()
            }
        }

    fun triggerPetBounce() {
        tapBounceTicks = 22
        invalidate()
    }

    private val density = resources.displayMetrics.density
    private val bgPaint = Paint().apply { color = Color.parseColor("#060B12") }
    private val scanlinePaint = Paint().apply {
        color = Color.parseColor("#0D1726")
        alpha = 95
    }
    private val pixelPaint = Paint().apply { isAntiAlias = false; style = Paint.Style.FILL }
    private val beamPaint = Paint().apply { isAntiAlias = true; style = Paint.Style.FILL }
    private val wavePaint = Paint().apply {
        isAntiAlias = true
        style = Paint.Style.STROKE
        strokeWidth = 1.9f * density.coerceAtLeast(1f) / 2f
    }
    private val pillBgPaint = Paint().apply {
        isAntiAlias = true
        style = Paint.Style.FILL
        color = Color.parseColor("#111D30")
        alpha = 215
    }
    private val pillBorderPaint = Paint().apply {
        isAntiAlias = true
        style = Paint.Style.STROKE
        strokeWidth = density.coerceAtLeast(1f)
    }
    private val hudPaint = Paint().apply {
        isAntiAlias = true
        typeface = Typeface.MONOSPACE
        textSize = density * 9.5f
    }
    private val wavePath = Path()
    private val beamPath = Path()
    private val pillRect = RectF()

    // Sprite 11x7 da Oito ('.' vazio, 'W' lã, 'H' cabeça, 'E' olho, 'Z' raio, 'L' perna)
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

    private val heartSprite = arrayOf(
        ".X.X.",
        "XXXXX",
        ".XXX.",
        "..X..",
    )

    private val ticker = object : Runnable {
        override fun run() {
            if (!running) return
            tick = (tick + 1) % 10000
            if (tapBounceTicks > 0) tapBounceTicks -= 1
            invalidate()
            val delay = if (mode == TerminalContextParser.ScreenMode.DEVOURER || mood == TerminalContextParser.SheepMood.ALERT) 44L else 62L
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

        // Scanlines sutis de LCD/CRT portátil
        val scanStep = (density * 3f).coerceAtLeast(3f)
        var syLine = 0f
        while (syLine < h) {
            canvas.drawRect(0f, syLine, w, syLine + 1f, scanlinePaint)
            syLine += scanStep
        }

        val (primary, secondary) = when {
            mood == TerminalContextParser.SheepMood.ALERT || mode == TerminalContextParser.ScreenMode.DEVOURER ->
                Color.parseColor("#F43F5E") to Color.parseColor("#C084FC")
            mood == TerminalContextParser.SheepMood.HAPPY ->
                Color.parseColor("#2EF2A5") to Color.parseColor("#FDE047")
            mode == TerminalContextParser.ScreenMode.CRONOS ->
                Color.parseColor("#38BDF8") to Color.parseColor("#2EF2A5")
            mode == TerminalContextParser.ScreenMode.CREATIVE ->
                Color.parseColor("#FBBF24") to Color.parseColor("#2EF2A5")
            mode == TerminalContextParser.ScreenMode.MAP ->
                Color.parseColor("#38BDF8") to Color.parseColor("#FBBF24")
            else ->
                Color.parseColor("#2EF2A5") to Color.parseColor("#38BDF8")
        }

        val px = (h / 13.0f).coerceIn(2.2f, 4.4f)
        val groundY = h - px * 1.4f

        // 1. Estrelas pixeladas cintilantes
        for (i in 0 until 16) {
            val sx = ((i * 67 + 23) % 92 + 4) / 100f * w
            val sy = ((i * 31 + 9) % 48 + 6) / 100f * h
            val twinkle = (tick / 5 + i * 3) % 7
            pixelPaint.color = if (twinkle < 2) secondary else primary
            pixelPaint.alpha = if (twinkle == 0) 225 else if (twinkle < 3) 120 else 50
            canvas.drawRect(sx, sy, sx + px * 0.8f, sy + px * 0.8f, pixelPaint)
        }
        pixelPaint.alpha = 255

        // 2. Retrato do chefe em cena (pixel art) ou o Farol dos Sonhos com feixe giratório
        drawPortraitOrLighthouse(canvas, w, h, px, groundY, secondary)

        // 3. Onda elétrica vetorial (pulso de sinal do Pasto)
        wavePath.reset()
        val baseY = h * 0.80f
        val amp = h * 0.10f
        val phase = tick * 0.20
        val step = (w / 44f).coerceAtLeast(6f)
        var x = 0f
        var first = true
        while (x <= w) {
            val y = baseY + (sin(x * 0.042 + phase) * amp).toFloat()
            if (first) {
                wavePath.moveTo(x, y)
                first = false
            } else {
                wavePath.lineTo(x, y)
            }
            x += step
        }
        wavePaint.color = primary
        wavePaint.alpha = 115
        canvas.drawPath(wavePath, wavePaint)

        if (mode == TerminalContextParser.ScreenMode.CRONOS) {
            wavePath.reset()
            x = 0f
            first = true
            while (x <= w) {
                val y = baseY + (sin(x * 0.042 - phase * 1.15) * amp).toFloat()
                if (first) {
                    wavePath.moveTo(x, y)
                    first = false
                } else {
                    wavePath.lineTo(x, y)
                }
                x += step
            }
            wavePaint.color = secondary
            wavePaint.alpha = 115
            canvas.drawPath(wavePath, wavePaint)
        }

        // 4. Cerca elétrica neon no centro do pasto
        val fenceX = w * 0.50f
        pixelPaint.color = Color.parseColor("#475569")
        canvas.drawRect(fenceX, groundY - px * 3.6f, fenceX + px, groundY, pixelPaint)
        canvas.drawRect(fenceX + px * 3f, groundY - px * 3.6f, fenceX + px * 4f, groundY, pixelPaint)
        pixelPaint.color = secondary
        canvas.drawRect(fenceX - px * 0.5f, groundY - px * 2.8f, fenceX + px * 4.5f, groundY - px * 2.1f, pixelPaint)
        canvas.drawRect(fenceX - px * 0.5f, groundY - px * 1.4f, fenceX + px * 4.5f, groundY - px * 0.7f, pixelPaint)

        // 5. Oito (ovelha elétrica em pixel art) trotando, saltando a cerca e reagindo ao humor
        val cyclePx = (w - px * 10f).coerceAtLeast(px * 26f) + px * 16f
        val speed = when {
            mode == TerminalContextParser.ScreenMode.DEVOURER -> px * 1.05f
            mood == TerminalContextParser.SheepMood.THINKING -> px * 0.42f
            else -> px * 0.65f
        }
        val sheepX = ((tick * speed) % cyclePx) - px * 10f
        val distToFence = abs((sheepX + px * 5.5f) - (fenceX + px * 2f))
        val jumpZone = px * 10.5f
        val fenceJump = if (distToFence < jumpZone) {
            val t = 1f - (distToFence / jumpZone)
            (sin(t * Math.PI * 0.5) * px * 4.4).toFloat()
        } else {
            0f
        }
        val petJump = if (tapBounceTicks > 0) {
            abs(sin(tapBounceTicks * 0.45)).toFloat() * px * 3.4f
        } else {
            0f
        }
        val trotBob = if ((tick / 4) % 2 == 0) px * 0.4f else 0f
        val jumpLift = maxOf(fenceJump, petJump) + trotBob
        val sheepY = groundY - px * 7f - jumpLift
        val sprite = if (jumpLift > px * 1.2f || (tick / 4) % 2 == 0) sheepFrameB else sheepFrameA
        val sheepSize = h * 0.62f
        spriteBox.set(sheepX, groundY - sheepSize - jumpLift + px, sheepX + sheepSize, groundY - jumpLift + px)
        val drewSprite = sprites?.draw(canvas, "sheep-east", tick / 2, spriteBox) == true

        for (r in if (drewSprite) IntRange.EMPTY else sprite.indices) {
            val rowStr = sprite[r]
            for (c in rowStr.indices) {
                val ch = rowStr[c]
                if (ch == '.') continue
                pixelPaint.color = when (ch) {
                    'W' -> Color.parseColor("#E2E8F0")
                    'Z' -> if ((tick / 3) % 2 == 0) Color.parseColor("#FDE047") else primary
                    'H' -> secondary
                    'E' -> Color.parseColor("#060B12")
                    'L' -> Color.parseColor("#94A3B8")
                    else -> primary
                }
                val rx = sheepX + c * px
                val ry = sheepY + r * px
                canvas.drawRect(rx, ry, rx + px + 0.5f, ry + px + 0.5f, pixelPaint)
            }
        }

        // Faíscas / coração Tamagotchi / balão de alerta acima da Oito
        if (jumpLift > px * 1.1f) {
            pixelPaint.color = primary
            canvas.drawRect(sheepX - px * 1.8f, sheepY + px * 3.8f, sheepX - px * 0.8f, sheepY + px * 4.8f, pixelPaint)
            pixelPaint.color = Color.parseColor("#FDE047")
            canvas.drawRect(sheepX - px * 3.4f, sheepY + px * 2.4f, sheepX - px * 2.4f, sheepY + px * 3.4f, pixelPaint)
        }
        if (mood == TerminalContextParser.SheepMood.HAPPY || tapBounceTicks > 6) {
            val hPx = px * 0.65f
            val hx = sheepX + px * 4.0f
            val hy = (sheepY - px * 3.2f + cos(tick * 0.3).toFloat() * px * 0.5f).coerceAtLeast(px * 0.6f)
            pixelPaint.color = Color.parseColor("#F472B6")
            for (r in heartSprite.indices) {
                for (c in heartSprite[r].indices) {
                    if (heartSprite[r][c] == 'X') {
                        canvas.drawRect(hx + c * hPx, hy + r * hPx, hx + (c + 1) * hPx, hy + (r + 1) * hPx, pixelPaint)
                    }
                }
            }
        }

        drawHud(canvas, primary)

        // Linha inferior de piso fósforo do visor Tamagotchi
        pixelPaint.color = primary
        pixelPaint.alpha = 85
        canvas.drawRect(0f, h - density, w, h, pixelPaint)
        pixelPaint.alpha = 255
    }

    private fun drawPortraitOrLighthouse(canvas: Canvas, w: Float, h: Float, px: Float, groundY: Float, secondary: Int) {
        val boss = portrait
        if (boss != null && sprites != null) {
            val size = h * 0.98f
            val bob = (sin(tick * 0.12) * px * 0.6).toFloat()
            spriteBox.set(w - size - px * 1.5f, h - size + bob, w - px * 1.5f, h + bob)
            sprites.draw(canvas, boss, tick / 3, spriteBox)
        } else {
            val lhX = w - px * 7.5f
            val lhTopY = groundY - px * 7.5f
            val beamSweep = sin(tick * 0.08).toFloat()
            beamPath.reset()
            beamPath.moveTo(lhX + px * 1.5f, lhTopY + px * 1.2f)
            beamPath.lineTo(lhX - px * 18f, lhTopY - px * 1.5f + beamSweep * px * 4.5f)
            beamPath.lineTo(lhX - px * 18f, lhTopY + px * 3.8f + beamSweep * px * 4.5f)
            beamPath.close()
            beamPaint.color = secondary
            beamPaint.alpha = 34
            canvas.drawPath(beamPath, beamPaint)

            // Torre do farol
            pixelPaint.color = Color.parseColor("#334155")
            canvas.drawRect(lhX, lhTopY + px * 2f, lhX + px * 3f, groundY, pixelPaint)
            pixelPaint.color = Color.parseColor("#64748B")
            canvas.drawRect(lhX + px * 0.5f, lhTopY + px * 3.5f, lhX + px * 2.5f, lhTopY + px * 5f, pixelPaint)
            // Lanterna do farol
            pixelPaint.color = if ((tick / 6) % 2 == 0) Color.parseColor("#FDE047") else secondary
            canvas.drawRect(lhX + px * 0.5f, lhTopY + px * 0.5f, lhX + px * 2.5f, lhTopY + px * 2f, pixelPaint)
        }
    }

    private fun drawHud(canvas: Canvas, primary: Int) {
        // 6. Mini HUD portátil (canto superior esquerdo: sala/modo + progresso)
        val badgeText = buildString {
            append(roomBadge.ifEmpty { "PG 17" }.uppercase())
            if (progressBadge.isNotEmpty()) {
                append(" · ")
                append(progressBadge)
            }
        }
        hudPaint.color = primary
        val textW = hudPaint.measureText(badgeText)
        val padH = density * 6f
        val pillH = density * 16f
        pillRect.set(density * 6f, density * 5f, density * 6f + textW + padH * 2f, density * 5f + pillH)
        canvas.drawRoundRect(pillRect, density * 5f, density * 5f, pillBgPaint)
        pillBorderPaint.color = primary
        pillBorderPaint.alpha = 130
        canvas.drawRoundRect(pillRect, density * 5f, density * 5f, pillBorderPaint)
        canvas.drawText(badgeText, pillRect.left + padH, pillRect.bottom - density * 4.5f, hudPaint)
    }
}
