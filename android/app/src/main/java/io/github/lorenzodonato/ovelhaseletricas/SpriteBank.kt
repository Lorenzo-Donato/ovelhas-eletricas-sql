package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Rect
import android.graphics.RectF

/**
 * Sprites em pixel art guardados em assets/sprites/<nome>/<quadro>.png (arte original do projeto,
 * gerada no PixelLab; os brutos ficam na branch sprites-brutos). Cada pasta é uma animação curta.
 * Os quadros são lidos uma vez e desenhados sem suavização, para o pixel continuar nítido em
 * qualquer escala de tela.
 */
internal class SpriteBank(private val context: Context) {
    private val cache = HashMap<String, List<Bitmap>>()
    private val src = Rect()
    private val paint = Paint().apply {
        isFilterBitmap = false
        isAntiAlias = false
        isDither = false
    }

    fun frames(name: String): List<Bitmap> = cache.getOrPut(name) {
        val files = runCatching { context.assets.list("sprites/$name") }.getOrNull().orEmpty()
            .filter { it.endsWith(".png") }
            .sortedBy { it.substringBefore('.').toIntOrNull() ?: Int.MAX_VALUE }
        files.mapNotNull { file ->
            runCatching {
                context.assets.open("sprites/$name/$file").use { BitmapFactory.decodeStream(it) }
            }.getOrNull()
        }
    }

    /** Desenha o quadro [tick] de [name] dentro de [dst], mantendo a proporção. */
    fun draw(canvas: Canvas, name: String, tick: Int, dst: RectF, alpha: Int = 255): Boolean {
        val list = frames(name)
        if (list.isEmpty()) return false
        val bmp = list[Math.floorMod(tick, list.size)]
        src.set(0, 0, bmp.width, bmp.height)
        val scale = minOf(dst.width() / bmp.width, dst.height() / bmp.height)
        val w = bmp.width * scale
        val h = bmp.height * scale
        val left = dst.centerX() - w / 2f
        val top = dst.bottom - h
        paint.alpha = alpha
        canvas.drawBitmap(bmp, src, RectF(left, top, left + w, top + h), paint)
        return true
    }

    companion object {
        // Chefe de cada distrito do mapa, na ordem das linhas (A–C, D–F, ...).
        val districtBosses = listOf(
            "anomalous-sheep",
            "three-headed-shepherd",
            "the-iris-shears",
            "the-archivist",
            "the-clockmaker",
            "the-astronaut-god",
        )
    }
}
