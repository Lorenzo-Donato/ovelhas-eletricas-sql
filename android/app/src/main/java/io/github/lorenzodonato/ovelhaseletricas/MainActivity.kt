package io.github.lorenzodonato.ovelhaseletricas

import android.app.Activity
import android.app.AlertDialog
import android.content.res.Configuration
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.text.InputType
import android.util.TypedValue
import android.view.Gravity
import android.view.KeyEvent
import android.view.View
import android.view.ViewGroup
import android.view.WindowInsets
import android.view.inputmethod.EditorInfo
import android.widget.Button
import android.widget.EditText
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.nio.ByteBuffer
import java.nio.CharBuffer
import java.nio.charset.CodingErrorAction
import java.nio.charset.StandardCharsets
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger

class MainActivity : Activity() {
    private val uiHandler = Handler(Looper.getMainLooper())
    private val ioExecutor = Executors.newSingleThreadExecutor()
    private val terminalBuffer = AnsiTerminalBuffer(maxLines = 1200)
    private val renderPending = AtomicBoolean(false)
    private val sessionSeq = AtomicInteger(0)

    private lateinit var runtime: PostgresRuntime
    private lateinit var statusDot: View
    private lateinit var statusLabel: TextView
    private lateinit var scrollView: ScrollView
    private lateinit var terminalView: TextView
    private lateinit var inputField: EditText
    private lateinit var sendButton: Button

    @Volatile
    private var ptyMasterFd: Int = -1

    @Volatile
    private var gamePid: Int = -1

    private var fontSizeSp: Float = 13f
    private val commandHistory = ArrayList<String>()
    private var historyIndex: Int = -1

    private data class QuickKey(
        val label: String,
        val payload: String,
        val immediate: Boolean = false,
        val isInterrupt: Boolean = false,
        val accentColor: Int = COLOR_SQL_CHIP,
    )

    private val quickKeys = listOf(
        QuickKey("Ctrl-C", "", isInterrupt = true, accentColor = COLOR_DANGER_CHIP),
        QuickKey("Enter", "", immediate = true, accentColor = COLOR_ACTION_CHIP),
        QuickKey("/dados", "/dados", immediate = true, accentColor = COLOR_CMD_CHIP),
        QuickKey("/esquema", "/esquema", immediate = true, accentColor = COLOR_CMD_CHIP),
        QuickKey("/dica", "/dica", immediate = true, accentColor = COLOR_CMD_CHIP),
        QuickKey("/checar", "/checar", immediate = true, accentColor = COLOR_CMD_CHIP),
        QuickKey("/guia", "/guia", immediate = true, accentColor = COLOR_CMD_CHIP),
        QuickKey("/voltar", "/voltar", immediate = true, accentColor = COLOR_CMD_CHIP),
        QuickKey("SELECT", "SELECT "),
        QuickKey("FROM", "FROM "),
        QuickKey("WHERE", "WHERE "),
        QuickKey("JOIN", "JOIN "),
        QuickKey("ON", "ON "),
        QuickKey("GROUP BY", "GROUP BY "),
        QuickKey("ORDER BY", "ORDER BY "),
        QuickKey("LIMIT", "LIMIT "),
        QuickKey(";", ";"),
        QuickKey("'", "'"),
        QuickKey("*", "*"),
        QuickKey("(", "("),
        QuickKey(")", ")"),
        QuickKey("=", " = "),
        QuickKey("<>", " <> "),
        QuickKey("AND", "AND "),
        QuickKey("OR", "OR "),
        QuickKey("AS", "AS "),
    )

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        runtime = PostgresRuntime(applicationContext)
        setContentView(buildUi())
        startSession()
    }

    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        terminalView.post { updatePtySize() }
    }

    override fun onDestroy() {
        super.onDestroy()
        sessionSeq.incrementAndGet()
        stopGameProcess()
        runtime.stop()
        ioExecutor.shutdownNow()
    }

    private fun buildUi(): View {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_BG)
            fitsSystemWindows = true
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT,
            )
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                setOnApplyWindowInsetsListener { view, insets ->
                    val bars = insets.getInsets(WindowInsets.Type.systemBars() or WindowInsets.Type.ime())
                    view.setPadding(bars.left, bars.top, bars.right, bars.bottom)
                    WindowInsets.CONSUMED
                }
            }
        }

        // 1. Barra superior compacta com status do PostgreSQL, zoom e reinício.
        val topBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_BAR)
            setPadding(dp(12), dp(8), dp(8), dp(8))
        }

        statusDot = View(this).apply {
            layoutParams = LinearLayout.LayoutParams(dp(10), dp(10)).apply {
                marginEnd = dp(8)
            }
            background = circleDrawable(COLOR_AMBER)
        }
        topBar.addView(statusDot)

        statusLabel = TextView(this).apply {
            text = getString(R.string.status_starting)
            setTextColor(COLOR_TEXT)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f)
            typeface = Typeface.MONOSPACE
            maxLines = 1
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }
        topBar.addView(statusLabel)

        topBar.addView(makeBarButton("A-") { adjustFontSize(-1.5f) })
        topBar.addView(makeBarButton("A+") { adjustFontSize(+1.5f) })
        topBar.addView(makeBarButton("↻") { confirmRestart() })
        root.addView(topBar)

        root.addView(makeDivider())

        // 2. Área principal do terminal fósforo.
        terminalView = TextView(this).apply {
            typeface = Typeface.MONOSPACE
            setTextColor(COLOR_TEXT)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, fontSizeSp)
            setLineSpacing(dp(2).toFloat(), 1.05f)
            setPadding(dp(10), dp(8), dp(10), dp(14))
            setTextIsSelectable(true)
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }

        scrollView = ScrollView(this).apply {
            isFillViewport = true
            setBackgroundColor(COLOR_BG)
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
            addView(terminalView)
        }
        root.addView(scrollView)

        root.addView(makeDivider())

        // 3. Faixa deslizável de atalhos SQL e comandos do laboratório.
        val quickStrip = HorizontalScrollView(this).apply {
            isHorizontalScrollBarEnabled = false
            setBackgroundColor(COLOR_BAR)
            setPadding(dp(6), dp(5), dp(6), dp(5))
        }
        val chipRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        for (key in quickKeys) {
            chipRow.addView(makeQuickChip(key))
        }
        quickStrip.addView(chipRow)
        root.addView(quickStrip)

        // 4. Barra de entrada SQL sem autocorretor + histórico ↑/↓ + Enviar.
        val inputBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_INPUT_BAR)
            setPadding(dp(6), dp(6), dp(6), dp(6))
        }

        inputBar.addView(makeSmallActionButton("↑") { navigateHistory(-1) })
        inputBar.addView(makeSmallActionButton("↓") { navigateHistory(+1) })

        inputField = EditText(this).apply {
            hint = getString(R.string.input_hint)
            setHintTextColor(COLOR_MUTED)
            setTextColor(COLOR_TEXT_BRIGHT)
            typeface = Typeface.MONOSPACE
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 14f)
            inputType = InputType.TYPE_CLASS_TEXT or
                InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS or
                InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
            imeOptions = EditorInfo.IME_ACTION_SEND or EditorInfo.IME_FLAG_NO_EXTRACT_UI
            maxLines = 4
            minHeight = dp(40)
            setPadding(dp(10), dp(6), dp(10), dp(6))
            background = roundedDrawable(COLOR_BG, COLOR_BORDER, dp(8))
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply {
                marginStart = dp(4)
                marginEnd = dp(6)
            }
            setOnEditorActionListener { _, actionId, event ->
                val isEnter = event != null && event.keyCode == KeyEvent.KEYCODE_ENTER && event.action == KeyEvent.ACTION_DOWN
                if (actionId == EditorInfo.IME_ACTION_SEND || actionId == EditorInfo.IME_ACTION_DONE || isEnter) {
                    submitCurrentInput()
                    true
                } else {
                    false
                }
            }
        }
        inputBar.addView(inputField)

        sendButton = Button(this).apply {
            text = "↵"
            contentDescription = getString(R.string.send_button)
            setTextColor(COLOR_BG)
            typeface = Typeface.DEFAULT_BOLD
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 17f)
            minWidth = dp(46)
            minimumWidth = dp(46)
            minHeight = dp(40)
            minimumHeight = dp(40)
            setPadding(dp(10), 0, dp(10), 0)
            background = roundedDrawable(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(8))
            setOnClickListener { submitCurrentInput() }
        }
        inputBar.addView(sendButton)

        root.addView(inputBar)
        return root
    }

    private fun startSession() {
        val currentSession = sessionSeq.incrementAndGet()
        setStatus(getString(R.string.status_starting), COLOR_AMBER)
        terminalBuffer.clear()
        appendSystemMessage("== Ovelhas Elétricas Sonham com SQL? (Android Offline) ==\n")
        appendSystemMessage("Modo seguro: sem acesso à internet, PostgreSQL 17 em socket Unix 0700.\n\n")

        ioExecutor.execute {
            try {
                stopGameProcess()
                runtime.start { msg ->
                    if (sessionSeq.get() == currentSession) {
                        appendSystemMessage("  • $msg\n")
                    }
                }
                if (sessionSeq.get() != currentSession) return@execute

                val cols = estimateColumns()
                val envList = runtime.gameEnvironment().entries.map { "${it.key}=${it.value}" }.toTypedArray()
                val argv = arrayOf(runtime.gameExecutablePath)
                val spawned = PtyBridge.nativeSpawnPty(
                    runtime.gameExecutablePath,
                    argv,
                    envList,
                    runtime.workDirPath,
                    cols,
                    32,
                ) ?: throw IllegalStateException("Não foi possível criar PTY nativo para o jogo.")

                val fd = spawned[0]
                val pid = spawned[1]
                ptyMasterFd = fd
                gamePid = pid

                uiHandler.post {
                    if (sessionSeq.get() == currentSession) {
                        setStatus(getString(R.string.status_ready), COLOR_PHOSPHOR)
                        terminalBuffer.clear()
                        scheduleRender()
                        updatePtySize()
                    }
                }

                startPtyReader(currentSession, fd, pid)
            } catch (t: Throwable) {
                if (sessionSeq.get() == currentSession) {
                    appendSystemMessage("\n[ERRO] ${t.message ?: t.javaClass.simpleName}\n")
                    appendSystemMessage("Toque em ↻ no canto superior direito para tentar novamente.\n")
                    uiHandler.post {
                        setStatus(getString(R.string.status_error), COLOR_ERROR)
                    }
                }
            }
        }
    }

    private fun startPtyReader(expectedSession: Int, fd: Int, pid: Int) {
        Thread({
            val raw = ByteArray(4096)
            val decoder = StandardCharsets.UTF_8.newDecoder()
                .onMalformedInput(CodingErrorAction.REPLACE)
                .onUnmappableCharacter(CodingErrorAction.REPLACE)
            var pending = ByteArray(0)
            val charBuf = CharBuffer.allocate(4096)

            while (sessionSeq.get() == expectedSession) {
                val n = PtyBridge.nativeRead(fd, raw)
                if (n <= 0) break

                val combined = if (pending.isEmpty()) {
                    ByteBuffer.wrap(raw, 0, n)
                } else {
                    val merged = ByteArray(pending.size + n)
                    System.arraycopy(pending, 0, merged, 0, pending.size)
                    System.arraycopy(raw, 0, merged, pending.size, n)
                    pending = ByteArray(0)
                    ByteBuffer.wrap(merged)
                }

                val out = StringBuilder()
                while (true) {
                    charBuf.clear()
                    val res = decoder.decode(combined, charBuf, false)
                    charBuf.flip()
                    if (charBuf.hasRemaining()) {
                        out.append(charBuf)
                    }
                    if (!res.isOverflow) break
                }
                if (combined.hasRemaining()) {
                    pending = ByteArray(combined.remaining())
                    combined.get(pending)
                }
                if (out.isNotEmpty()) {
                    terminalBuffer.append(out.toString())
                    scheduleRender()
                }
            }

            val exitCode = PtyBridge.nativeWaitPid(pid)
            PtyBridge.nativeCloseFd(fd)
            if (ptyMasterFd == fd) ptyMasterFd = -1
            if (gamePid == pid) gamePid = -1

            if (sessionSeq.get() == expectedSession) {
                appendSystemMessage("\n\n[Sessão encerrada (código $exitCode). Toque em ↻ para jogar novamente.]\n")
                uiHandler.post {
                    setStatus(getString(R.string.status_stopped), COLOR_MUTED)
                }
            }
        }, "pty-reader-$expectedSession").apply {
            isDaemon = true
            start()
        }
    }

    private fun stopGameProcess() {
        val pid = gamePid
        val fd = ptyMasterFd
        gamePid = -1
        ptyMasterFd = -1
        if (pid > 0) {
            PtyBridge.nativeSignalGroup(pid, PtyBridge.SIGTERM)
        }
        if (fd >= 0) {
            PtyBridge.nativeCloseFd(fd)
        }
    }

    private fun submitCurrentInput() {
        val text = inputField.text?.toString() ?: ""
        inputField.setText("")
        if (text.trim().isNotEmpty()) {
            if (commandHistory.isEmpty() || commandHistory.last() != text) {
                commandHistory.add(text)
                if (commandHistory.size > 160) {
                    commandHistory.removeAt(0)
                }
            }
        }
        historyIndex = commandHistory.size
        sendLineToPty(text)
    }

    private fun sendLineToPty(line: String) {
        val fd = ptyMasterFd
        if (fd < 0) return
        val bytes = (line + "\n").toByteArray(StandardCharsets.UTF_8)
        ioExecutor.execute {
            PtyBridge.nativeWrite(fd, bytes)
        }
    }

    private fun sendCtrlC() {
        val fd = ptyMasterFd
        val pid = gamePid
        if (fd < 0 && pid <= 0) return
        ioExecutor.execute {
            if (fd >= 0) {
                PtyBridge.nativeWrite(fd, byteArrayOf(0x03))
            }
            if (pid > 0) {
                PtyBridge.nativeSignalGroup(pid, PtyBridge.SIGINT)
            }
        }
    }

    private fun insertAtCursor(snippet: String) {
        val editable = inputField.text ?: return
        val start = inputField.selectionStart.coerceAtLeast(0)
        val end = inputField.selectionEnd.coerceAtLeast(0)
        val lo = minOf(start, end)
        val hi = maxOf(start, end)
        editable.replace(lo, hi, snippet)
        inputField.setSelection(lo + snippet.length)
        inputField.requestFocus()
    }

    private fun navigateHistory(delta: Int) {
        if (commandHistory.isEmpty()) return
        if (historyIndex < 0) historyIndex = commandHistory.size
        val next = (historyIndex + delta).coerceIn(0, commandHistory.size)
        historyIndex = next
        val value = if (next < commandHistory.size) commandHistory[next] else ""
        inputField.setText(value)
        inputField.setSelection(value.length)
    }

    private fun adjustFontSize(deltaSp: Float) {
        fontSizeSp = (fontSizeSp + deltaSp).coerceIn(9.5f, 20f)
        terminalView.setTextSize(TypedValue.COMPLEX_UNIT_SP, fontSizeSp)
        terminalView.post { updatePtySize() }
    }

    private fun estimateColumns(): Int {
        val widthPx = terminalView.width.takeIf { it > 0 } ?: resources.displayMetrics.widthPixels
        val usablePx = (widthPx - dp(24)).coerceAtLeast(160)
        val charWidth = terminalView.paint.measureText("M").takeIf { it > 0f } ?: dp(8).toFloat()
        return (usablePx / charWidth).toInt().coerceIn(32, 110)
    }

    private fun updatePtySize() {
        val fd = ptyMasterFd
        val pid = gamePid
        if (fd < 0) return
        val cols = estimateColumns()
        ioExecutor.execute {
            PtyBridge.nativeResize(fd, pid, cols, 32)
        }
    }

    private fun confirmRestart() {
        AlertDialog.Builder(this)
            .setTitle(R.string.restart_title)
            .setMessage(R.string.restart_message)
            .setPositiveButton(R.string.restart_confirm) { _, _ -> startSession() }
            .setNegativeButton(R.string.cancel, null)
            .show()
    }

    private fun appendSystemMessage(msg: String) {
        terminalBuffer.append(msg)
        scheduleRender()
    }

    private fun scheduleRender() {
        if (!renderPending.compareAndSet(false, true)) return
        uiHandler.postDelayed({
            renderPending.set(false)
            val rendered = terminalBuffer.render()
            terminalView.text = rendered
            scrollView.post { scrollView.fullScroll(View.FOCUS_DOWN) }
        }, 30L)
    }

    private fun setStatus(text: String, dotColor: Int) {
        statusLabel.text = text
        statusDot.background = circleDrawable(dotColor)
    }

    private fun makeBarButton(label: String, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(COLOR_TEXT)
        typeface = Typeface.MONOSPACE
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 12.5f)
        isAllCaps = false
        minWidth = dp(36)
        minimumWidth = dp(36)
        minHeight = dp(32)
        minimumHeight = dp(32)
        setPadding(dp(8), 0, dp(8), 0)
        background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(6))
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            dp(32),
        ).apply {
            marginStart = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeSmallActionButton(label: String, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(COLOR_TEXT)
        typeface = Typeface.MONOSPACE
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 14f)
        minWidth = dp(34)
        minimumWidth = dp(34)
        minHeight = dp(40)
        minimumHeight = dp(40)
        setPadding(dp(4), 0, dp(4), 0)
        background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(7))
        layoutParams = LinearLayout.LayoutParams(dp(34), dp(40)).apply {
            marginEnd = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeQuickChip(key: QuickKey): Button = Button(this).apply {
        text = key.label
        setTextColor(key.accentColor)
        typeface = Typeface.MONOSPACE
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
        isAllCaps = false
        minWidth = dp(34)
        minimumWidth = dp(34)
        minHeight = dp(32)
        minimumHeight = dp(32)
        setPadding(dp(10), 0, dp(10), 0)
        background = roundedDrawable(COLOR_CHIP_BG, key.accentColor, dp(7))
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            dp(32),
        ).apply {
            marginEnd = dp(6)
        }
        setOnClickListener {
            when {
                key.isInterrupt -> sendCtrlC()
                key.immediate -> sendLineToPty(key.payload)
                else -> insertAtCursor(key.payload)
            }
        }
    }

    private fun makeDivider(): View = View(this).apply {
        setBackgroundColor(COLOR_BORDER)
        layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 1)
    }

    private fun roundedDrawable(fill: Int, stroke: Int, radiusPx: Int): GradientDrawable = GradientDrawable().apply {
        shape = GradientDrawable.RECTANGLE
        setColor(fill)
        setStroke(1, stroke)
        cornerRadius = radiusPx.toFloat()
    }

    private fun circleDrawable(color: Int): GradientDrawable = GradientDrawable().apply {
        shape = GradientDrawable.OVAL
        setColor(color)
    }

    private fun dp(value: Int): Int =
        TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value.toFloat(), resources.displayMetrics).toInt()

    companion object {
        private val COLOR_BG = Color.parseColor("#0A0E14")
        private val COLOR_BAR = Color.parseColor("#0F1622")
        private val COLOR_INPUT_BAR = Color.parseColor("#111A29")
        private val COLOR_CHIP_BG = Color.parseColor("#162235")
        private val COLOR_BORDER = Color.parseColor("#23344D")
        private val COLOR_TEXT = Color.parseColor("#D9E6F2")
        private val COLOR_TEXT_BRIGHT = Color.parseColor("#F8FAFC")
        private val COLOR_MUTED = Color.parseColor("#7D91AA")
        private val COLOR_PHOSPHOR = Color.parseColor("#2EF2A5")
        private val COLOR_AMBER = Color.parseColor("#FBBF24")
        private val COLOR_ERROR = Color.parseColor("#F87171")
        private val COLOR_SQL_CHIP = Color.parseColor("#2EF2A5")
        private val COLOR_CMD_CHIP = Color.parseColor("#38BDF8")
        private val COLOR_ACTION_CHIP = Color.parseColor("#FBBF24")
        private val COLOR_DANGER_CHIP = Color.parseColor("#F87171")
    }
}
