package io.github.lorenzodonato.ovelhaseletricas

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
import android.content.Intent
import android.content.res.Configuration
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.text.Editable
import android.text.InputType
import android.text.Layout
import android.text.TextUtils
import android.text.TextWatcher
import android.util.TypedValue
import android.view.Gravity
import android.view.KeyEvent
import android.view.View
import android.view.ViewGroup
import android.view.WindowInsets
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputMethodManager
import android.widget.Button
import android.widget.EditText
import android.widget.FrameLayout
import android.widget.HorizontalScrollView
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import java.io.File
import java.nio.ByteBuffer
import java.nio.CharBuffer
import java.nio.charset.CodingErrorAction
import java.nio.charset.StandardCharsets
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger

class MainActivity : Activity() {
    private val uiHandler = Handler(Looper.getMainLooper())
    private val lifecycleExecutor = Executors.newSingleThreadExecutor { r ->
        Thread(r, "ovelhas-lifecycle").apply { isDaemon = false }
    }
    private val ptyWriteExecutor = Executors.newSingleThreadExecutor { r ->
        Thread(r, "ovelhas-pty-io").apply { isDaemon = true }
    }
    private val renderPending = AtomicBoolean(false)
    private val destroyed = AtomicBoolean(false)
    private val sessionSeq = AtomicInteger(0)

    private lateinit var monoRegular: Typeface
    private lateinit var monoBold: Typeface
    private lateinit var terminalBuffer: AnsiTerminalBuffer
    private lateinit var runtime: PostgresRuntime

    private lateinit var statusDot: View
    private lateinit var statusLabel: TextView
    private lateinit var bannerView: ElectricSheepBannerView
    private lateinit var bannerToggleButton: Button
    private lateinit var expandButton: Button
    private lateinit var hingeModeLabel: TextView
    private lateinit var contentHost: LinearLayout
    private lateinit var terminalPane: LinearLayout
    private lateinit var terminalBezel: LinearLayout
    private lateinit var splitDivider: View
    private lateinit var controlsPane: LinearLayout
    private lateinit var scrollView: ScrollView
    private lateinit var terminalView: TextView
    private lateinit var contextDeckContainer: LinearLayout
    private lateinit var builderDrawer: LinearLayout
    private lateinit var builderGridScroll: ScrollView
    private lateinit var builderSizeButton: Button
    private lateinit var builderTabRow: LinearLayout
    private lateinit var builderGridContainer: LinearLayout
    private lateinit var builderToggleButton: Button
    private lateinit var inputField: EditText
    private lateinit var sendButton: Button

    private val ptyLock = Any()

    private inner class PtySession(val fd: Int, val pid: Int) {
        val closing = AtomicBoolean(false)
        private val fdClosed = AtomicBoolean(false)

        @Volatile
        var readerThread: Thread? = null

        fun write(bytes: ByteArray) {
            synchronized(ptyLock) {
                if (fdClosed.get() || closing.get()) return
                PtyBridge.nativeWrite(fd, bytes)
            }
        }

        fun resize(cols: Int, rows: Int) {
            synchronized(ptyLock) {
                if (fdClosed.get() || closing.get()) return
                PtyBridge.nativeResize(fd, pid, cols, rows)
            }
        }

        fun sendInterrupt() {
            synchronized(ptyLock) {
                if (fdClosed.get() || closing.get()) return
                PtyBridge.nativeWrite(fd, byteArrayOf(0x03))
                PtyBridge.nativeSignalGroup(pid, PtyBridge.SIGINT)
            }
        }

        fun closeFdOnce() {
            synchronized(ptyLock) {
                if (fdClosed.compareAndSet(false, true)) {
                    PtyBridge.nativeCloseFd(fd)
                }
            }
        }
    }

    private var activeSession: PtySession? = null

    private var fontSizeSp: Float = 11.5f
    private var lastMeasuredCols: Int = 46
    private var bannerVisible: Boolean = true
    private var builderVisible: Boolean = false
    private var builderSizeLevel: Int = 0 // 0 = Normal, 1 = Grande, 2 = Amplo
    private var activeBuilderTab: Int = 0
    private var currentContext = TerminalContextParser.Context(
        mode = TerminalContextParser.ScreenMode.GENERIC,
        menuOptions = emptyList(),
        tables = emptyList(),
        columns = emptyList(),
        hasDevorador = false,
        hasChefe = false,
        hasLobo = false,
        isEnglish = false,
        roomBadge = "ESTAÇÃO",
        progressBadge = "",
        mood = TerminalContextParser.SheepMood.IDLE,
    )
    private var lastContextKey: String = ""

    private val commandHistory = ArrayList<String>()
    private var historyIndex: Int = -1

    private data class ChipSpec(
        val label: String,
        val payload: String,
        val accentColor: Int,
        val immediate: Boolean = false,
        val isInterrupt: Boolean = false,
        val replacePrefix: Boolean = false,
    )

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        loadBundledFonts()
        terminalBuffer = AnsiTerminalBuffer(maxLines = 1200, boldTypeface = monoBold)
        fontSizeSp = computeInitialFontSp()
        runtime = PostgresRuntime(applicationContext)
        setContentView(buildUi())
        startSession()
    }

    override fun onConfigurationChanged(newConfig: Configuration) {
        super.onConfigurationChanged(newConfig)
        applyOrientationLayout(newConfig.orientation)
        terminalView.post {
            updatePtySizeAndRerender()
            refreshContextDeck(force = true)
            if (builderVisible) rebuildBuilderGrid()
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        destroyed.set(true)
        sessionSeq.incrementAndGet()
        uiHandler.removeCallbacksAndMessages(null)
        ptyWriteExecutor.shutdownNow()
        val rt = runtime
        lifecycleExecutor.execute {
            runCatching { stopGameProcess() }
            runCatching { rt.stop() }
        }
        lifecycleExecutor.shutdown()
    }

    private fun loadBundledFonts() {
        monoRegular = runCatching {
            Typeface.createFromAsset(assets, "fonts/JetBrainsMonoNL-Regular.ttf")
        }.getOrElse { Typeface.MONOSPACE }
        monoBold = runCatching {
            Typeface.createFromAsset(assets, "fonts/JetBrainsMonoNL-Bold.ttf")
        }.getOrElse { Typeface.create(monoRegular, Typeface.BOLD) }
    }

    private fun computeInitialFontSp(): Float {
        // Ajusta a fonte para caber ~46-50 colunas legíveis dentro da moldura LCD do celular
        // (sem nunca precisar de scroll horizontal e mantendo o mapa e a arte perfeitos).
        val dm = resources.displayMetrics
        val widthDp = dm.widthPixels / dm.density
        val usableDp = (widthDp - 34f).coerceAtLeast(260f)
        val idealSp = usableDp / (48f * 0.61f)
        return idealSp.coerceIn(10.0f, 13.2f)
    }

    private fun buildUi(): View {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_CHASSIS)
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

        // 1. Cabeçalho compacto do portátil (PSP / 3DS Status Strip + gatilhos L/R)
        val topBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_CHASSIS)
            setPadding(dp(8), dp(5), dp(8), dp(4))
        }

        val sheepIcon = ImageView(this).apply {
            setImageResource(R.drawable.ic_electric_sheep)
            layoutParams = LinearLayout.LayoutParams(dp(19), dp(19)).apply {
                marginEnd = dp(6)
            }
        }
        topBar.addView(sheepIcon)

        statusDot = View(this).apply {
            layoutParams = LinearLayout.LayoutParams(dp(8), dp(8)).apply {
                marginEnd = dp(6)
            }
            background = circleDrawable(COLOR_AMBER)
        }
        topBar.addView(statusDot)

        statusLabel = TextView(this).apply {
            text = getString(R.string.status_starting)
            setTextColor(COLOR_TEXT)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f)
            typeface = monoBold
            maxLines = 1
            ellipsize = TextUtils.TruncateAt.END
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }
        topBar.addView(statusLabel)

        bannerToggleButton = makeBarButton("⚡", COLOR_PHOSPHOR) { toggleBanner() }
        topBar.addView(bannerToggleButton)
        expandButton = makeBarButton("⊞", COLOR_CMD_CHIP) { toggleExpandedTableView() }
        topBar.addView(expandButton)
        topBar.addView(makeBarButton("☰", COLOR_TEXT_BRIGHT) { showCommandSheet() })
        topBar.addView(makeBarButton("A-", COLOR_TEXT) { adjustFontSize(-0.8f) })
        topBar.addView(makeBarButton("A+", COLOR_TEXT) { adjustFontSize(+0.8f) })
        topBar.addView(makeBarButton("↻", COLOR_AMBER) { confirmRestart() })
        root.addView(topBar)

        // Container principal reativo:
        // - Retrato (Nintendo DS / Tamagotchi): Tela Superior (Visor + Miniterminal) em cima, Deck tátil embaixo.
        // - Paisagem (PSP / Switch): Tela LCD à esquerda, Deck tátil à direita.
        contentHost = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
        }

        // 2. TELA SUPERIOR — Moldura LCD Portátil (sem HorizontalScrollView!)
        terminalPane = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_CHASSIS)
            setPadding(dp(6), dp(2), dp(6), dp(4))
        }

        terminalBezel = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = roundedDrawable(COLOR_LCD_BG, COLOR_BEZEL_BORDER, dp(12), strokePx = dp(1).coerceAtLeast(2))
            setPadding(dp(2), dp(2), dp(2), dp(2))
            clipToOutline = true
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
        }

        // Visor Tamagotchi vivo integrado no topo da tela LCD
        bannerView = ElectricSheepBannerView(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(46),
            )
            setOnClickListener {
                triggerPetBounce()
            }
            setOnLongClickListener {
                toggleBanner()
                true
            }
        }
        terminalBezel.addView(bannerView)

        // Miniterminal direto dentro do ScrollView: ZERO scroll horizontal!
        terminalView = TextView(this).apply {
            typeface = monoRegular
            setTextColor(COLOR_TEXT)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, fontSizeSp)
            setLineSpacing(dp(1).toFloat(), 1.12f)
            setPadding(dp(8), dp(6), dp(8), dp(12))
            setTextIsSelectable(true)
            setHorizontallyScrolling(false)
            breakStrategy = Layout.BREAK_STRATEGY_SIMPLE
            hyphenationFrequency = Layout.HYPHENATION_FREQUENCY_NONE
            layoutParams = FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
            addOnLayoutChangeListener { _, left, _, right, _, oldLeft, _, oldRight, _ ->
                if ((right - left) != (oldRight - oldLeft) && (right - left) > 0) {
                    post { updatePtySizeAndRerender() }
                }
            }
        }

        scrollView = ScrollView(this).apply {
            isFillViewport = true
            isVerticalScrollBarEnabled = true
            setBackgroundColor(COLOR_LCD_BG)
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
            addView(terminalView)
        }
        terminalBezel.addView(scrollView)
        terminalPane.addView(terminalBezel)
        contentHost.addView(terminalPane)

        // 3. Dobradiça estilo Nintendo DS / 3DS (separação visual limpa entre telas)
        splitDivider = makeDivider(COLOR_BEZEL_BORDER)
        contentHost.addView(splitDivider)

        // 4. DECK INFERIOR — Controles táteis estilo Nintendo DS / PSP (sem scroll horizontal!)
        controlsPane = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_DECK_BG)
        }

        val hingeStrip = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_HINGE)
            setPadding(dp(10), dp(3), dp(10), dp(3))
        }
        hingeModeLabel = TextView(this).apply {
            text = "● ESTAÇÃO · TOQUE PARA ESCOLHER"
            setTextColor(COLOR_PHOSPHOR)
            typeface = monoBold
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 9.5f)
            maxLines = 1
            ellipsize = TextUtils.TruncateAt.END
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }
        hingeStrip.addView(hingeModeLabel)
        controlsPane.addView(hingeStrip)

        // Área adaptativa do deck inferior (Grade de Menu / D-Pad do Mapa / Grade SQL & Autocomplete)
        contextDeckContainer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_DECK_BG)
            setPadding(dp(6), dp(5), dp(6), dp(4))
        }
        controlsPane.addView(contextDeckContainer)

        // Gaveta expansível "Montar SQL"
        builderDrawer = buildSqlBuilderDrawer()
        builderDrawer.visibility = View.GONE
        controlsPane.addView(builderDrawer)

        controlsPane.addView(makeDivider(COLOR_BORDER))

        // 5. Barra de entrada portátil: [SQL] [↑] [↓] [EditText] [↵]
        val inputBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_INPUT_BAR)
            setPadding(dp(6), dp(5), dp(6), dp(6))
        }

        builderToggleButton = makeSmallActionButton("SQL", COLOR_PHOSPHOR) { toggleBuilderDrawer() }.apply {
            layoutParams = LinearLayout.LayoutParams(dp(42), dp(40)).apply {
                marginEnd = dp(4)
            }
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
        }
        inputBar.addView(builderToggleButton)
        inputBar.addView(makeSmallActionButton("↑", COLOR_TEXT) { navigateHistory(-1) })
        inputBar.addView(makeSmallActionButton("↓", COLOR_TEXT) { navigateHistory(+1) })

        inputField = EditText(this).apply {
            hint = getString(R.string.input_hint)
            setHintTextColor(COLOR_MUTED)
            setTextColor(COLOR_TEXT_BRIGHT)
            typeface = monoRegular
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            inputType = InputType.TYPE_CLASS_TEXT or
                InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS or
                InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
            imeOptions = EditorInfo.IME_ACTION_SEND or EditorInfo.IME_FLAG_NO_EXTRACT_UI
            maxLines = 5
            isVerticalScrollBarEnabled = true
            minHeight = dp(40)
            setPadding(dp(10), dp(6), dp(10), dp(6))
            background = roundedDrawable(COLOR_LCD_BG, COLOR_BORDER, dp(9))
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply {
                marginStart = dp(2)
                marginEnd = dp(6)
            }
            addTextChangedListener(object : TextWatcher {
                override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}
                override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {}
                override fun afterTextChanged(s: Editable?) {
                    refreshContextDeck(force = true)
                }
            })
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
            setTextColor(COLOR_LCD_BG)
            typeface = monoBold
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 17f)
            minWidth = dp(46)
            minimumWidth = dp(46)
            minHeight = dp(40)
            minimumHeight = dp(40)
            setPadding(dp(10), 0, dp(10), 0)
            background = roundedDrawable(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(10))
            setOnClickListener { submitCurrentInput() }
        }
        inputBar.addView(sendButton)

        controlsPane.addView(inputBar)
        contentHost.addView(controlsPane)
        root.addView(contentHost)
        applyOrientationLayout(resources.configuration.orientation)
        refreshContextDeck(force = true)
        return root
    }

    private fun isLandscape(orientation: Int = resources.configuration.orientation): Boolean =
        orientation == Configuration.ORIENTATION_LANDSCAPE

    private fun applyOrientationLayout(orientation: Int) {
        val landscape = isLandscape(orientation)
        contentHost.orientation = if (landscape) LinearLayout.HORIZONTAL else LinearLayout.VERTICAL

        if (landscape) {
            terminalPane.layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1.32f)
            splitDivider.layoutParams = LinearLayout.LayoutParams(dp(1).coerceAtLeast(1), ViewGroup.LayoutParams.MATCH_PARENT)
            controlsPane.layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1.0f)
            bannerView.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(34))
            if (!builderVisible && (currentContext.mode == TerminalContextParser.ScreenMode.SQL ||
                    currentContext.mode == TerminalContextParser.ScreenMode.DEVOURER ||
                    currentContext.mode == TerminalContextParser.ScreenMode.CRONOS)
            ) {
                builderVisible = true
                builderDrawer.visibility = View.VISIBLE
                builderToggleButton.background = roundedDrawable(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(7))
                builderToggleButton.setTextColor(COLOR_LCD_BG)
                rebuildBuilderTabs()
                rebuildBuilderGrid()
            }
        } else {
            terminalPane.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f)
            splitDivider.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(1).coerceAtLeast(1))
            controlsPane.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            bannerView.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(46))
        }
        applyBuilderHeight()
        contentHost.requestLayout()
    }

    private fun toggleBanner() {
        bannerVisible = !bannerVisible
        bannerView.visibility = if (bannerVisible) View.VISIBLE else View.GONE
        bannerToggleButton.setTextColor(if (bannerVisible) COLOR_PHOSPHOR else COLOR_MUTED)
    }

    private fun toggleExpandedTableView() {
        val cmd = if (currentContext.isEnglish) "/expand" else "/expandir"
        if (currentContext.mode == TerminalContextParser.ScreenMode.SQL ||
            currentContext.mode == TerminalContextParser.ScreenMode.DEVOURER ||
            currentContext.mode == TerminalContextParser.ScreenMode.CREATIVE
        ) {
            sendLineToPty(cmd)
        } else {
            Toast.makeText(
                this,
                "Dentro de uma sala SQL, ⊞ alterna tabelas entre grade e fichas verticais ($cmd).",
                Toast.LENGTH_SHORT,
            ).show()
        }
    }

    private fun cycleBuilderHeight() {
        builderSizeLevel = (builderSizeLevel + 1) % 3
        applyBuilderHeight()
        rebuildBuilderGrid()
    }

    private fun applyBuilderHeight() {
        val landscape = isLandscape()
        if (landscape) {
            builderDrawer.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f)
            builderGridScroll.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f).apply {
                topMargin = dp(5)
                bottomMargin = dp(5)
            }
            builderSizeButton.text = if (builderSizeLevel == 0) "⇕ Normal" else "⇕ Grande"
        } else {
            val targetDp = when (builderSizeLevel) {
                1 -> 244
                2 -> 332
                else -> 156
            }
            builderDrawer.layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
            builderGridScroll.layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(targetDp),
            ).apply {
                topMargin = dp(5)
                bottomMargin = dp(5)
            }
            builderSizeButton.text = when (builderSizeLevel) {
                1 -> "⇕ Grande"
                2 -> "⇕ Amplo"
                else -> "⇕ Normal"
            }
        }
    }

    private fun buildSqlBuilderDrawer(): LinearLayout {
        val drawer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_DRAWER_BG)
            setPadding(dp(6), dp(6), dp(6), dp(6))
        }

        val headerRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }

        val tabScroll = HorizontalScrollView(this).apply {
            isHorizontalScrollBarEnabled = false
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }
        builderTabRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        tabScroll.addView(builderTabRow)
        headerRow.addView(tabScroll)

        builderSizeButton = makeBarButton("⇕ Normal", COLOR_AMBER) { cycleBuilderHeight() }.apply {
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f)
        }
        headerRow.addView(builderSizeButton)
        drawer.addView(headerRow)

        builderGridScroll = ScrollView(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(156),
            ).apply {
                topMargin = dp(5)
                bottomMargin = dp(5)
            }
        }
        builderGridContainer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }
        builderGridScroll.addView(builderGridContainer)
        drawer.addView(builderGridScroll)

        val footer = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        footer.addView(makeFooterButton("⌫ Palavra", COLOR_AMBER) { deleteLastToken() })
        footer.addView(makeFooterButton("⤢ Editor", COLOR_FUNC_CHIP) { showMultilineEditor() })
        footer.addView(makeFooterButton("Limpar", COLOR_DANGER_CHIP) { inputField.setText("") })
        footer.addView(makeFooterButton("⌨ Teclado", COLOR_CMD_CHIP) {
            toggleBuilderDrawer(show = false)
            inputField.requestFocus()
            val imm = getSystemService(Context.INPUT_METHOD_SERVICE) as? InputMethodManager
            imm?.showSoftInput(inputField, InputMethodManager.SHOW_IMPLICIT)
        })
        footer.addView(makeFooterButton("▶ Enviar", COLOR_PHOSPHOR) { submitCurrentInput() })
        drawer.addView(footer)

        return drawer
    }

    private fun toggleBuilderDrawer(show: Boolean = !builderVisible) {
        builderVisible = show
        builderDrawer.visibility = if (show) View.VISIBLE else View.GONE
        builderToggleButton.background = roundedDrawable(
            if (show) COLOR_PHOSPHOR else COLOR_CHIP_BG,
            COLOR_PHOSPHOR,
            dp(8),
        )
        builderToggleButton.setTextColor(if (show) COLOR_LCD_BG else COLOR_PHOSPHOR)
        if (show) {
            val imm = getSystemService(Context.INPUT_METHOD_SERVICE) as? InputMethodManager
            imm?.hideSoftInputFromWindow(inputField.windowToken, 0)
            applyBuilderHeight()
            rebuildBuilderTabs()
            rebuildBuilderGrid()
        }
    }

    private fun rebuildBuilderTabs() {
        builderTabRow.removeAllViews()
        val tabs = if (currentContext.isEnglish) {
            listOf("Tables & Cols", "Clauses", "Operators", "Functions & DDL", "Commands")
        } else {
            listOf("Tabelas & Cols", "Cláusulas", "Operadores", "Funções & DDL", "Comandos")
        }
        tabs.forEachIndexed { idx, title ->
            val selected = idx == activeBuilderTab
            val btn = Button(this).apply {
                text = title
                typeface = if (selected) monoBold else monoRegular
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
                isAllCaps = false
                setTextColor(if (selected) COLOR_LCD_BG else COLOR_TEXT)
                minHeight = dp(29)
                minimumHeight = dp(29)
                setPadding(dp(10), 0, dp(10), 0)
                background = roundedDrawable(
                    if (selected) COLOR_PHOSPHOR else COLOR_CHIP_BG,
                    if (selected) COLOR_PHOSPHOR else COLOR_BORDER,
                    dp(14),
                )
                layoutParams = LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT,
                    dp(29),
                ).apply { marginEnd = dp(6) }
                setOnClickListener {
                    activeBuilderTab = idx
                    rebuildBuilderTabs()
                    rebuildBuilderGrid()
                }
            }
            builderTabRow.addView(btn)
        }
    }

    private fun rebuildBuilderGrid() {
        builderGridContainer.removeAllViews()
        val chips = when (activeBuilderTab) {
            0 -> buildSchemaChips()
            1 -> listOf(
                ChipSpec("SELECT", "SELECT ", COLOR_SQL_CHIP),
                ChipSpec("DISTINCT", "DISTINCT ", COLOR_SQL_CHIP),
                ChipSpec("FROM", "FROM ", COLOR_SQL_CHIP),
                ChipSpec("WHERE", "WHERE ", COLOR_SQL_CHIP),
                ChipSpec("JOIN", "JOIN ", COLOR_SQL_CHIP),
                ChipSpec("LEFT JOIN", "LEFT JOIN ", COLOR_SQL_CHIP),
                ChipSpec("ON", "ON ", COLOR_SQL_CHIP),
                ChipSpec("USING", "USING (", COLOR_SQL_CHIP),
                ChipSpec("GROUP BY", "GROUP BY ", COLOR_SQL_CHIP),
                ChipSpec("HAVING", "HAVING ", COLOR_SQL_CHIP),
                ChipSpec("ORDER BY", "ORDER BY ", COLOR_SQL_CHIP),
                ChipSpec("DESC", "DESC ", COLOR_SQL_CHIP),
                ChipSpec("LIMIT", "LIMIT ", COLOR_SQL_CHIP),
                ChipSpec("WITH", "WITH ", COLOR_SQL_CHIP),
                ChipSpec("AS", "AS ", COLOR_SQL_CHIP),
                ChipSpec("UNION", "UNION ", COLOR_SQL_CHIP),
                ChipSpec("EXCEPT", "EXCEPT ", COLOR_SQL_CHIP),
                ChipSpec("FETCH TIES", "FETCH FIRST 1 ROW WITH TIES", COLOR_SQL_CHIP),
            )
            2 -> listOf(
                ChipSpec("*", "* ", COLOR_AMBER),
                ChipSpec(",", ", ", COLOR_AMBER),
                ChipSpec(";", ";", COLOR_AMBER),
                ChipSpec("(", "(", COLOR_AMBER),
                ChipSpec(")", ")", COLOR_AMBER),
                ChipSpec("'", "'", COLOR_AMBER),
                ChipSpec("=", " = ", COLOR_AMBER),
                ChipSpec("<>", " <> ", COLOR_AMBER),
                ChipSpec("<", " < ", COLOR_AMBER),
                ChipSpec("<=", " <= ", COLOR_AMBER),
                ChipSpec(">", " > ", COLOR_AMBER),
                ChipSpec(">=", " >= ", COLOR_AMBER),
                ChipSpec("AND", "AND ", COLOR_SQL_CHIP),
                ChipSpec("OR", "OR ", COLOR_SQL_CHIP),
                ChipSpec("NOT", "NOT ", COLOR_SQL_CHIP),
                ChipSpec("IS NULL", "IS NULL ", COLOR_SQL_CHIP),
                ChipSpec("IS NOT NULL", "IS NOT NULL ", COLOR_SQL_CHIP),
                ChipSpec("BETWEEN", "BETWEEN ", COLOR_SQL_CHIP),
                ChipSpec("IN (", "IN (", COLOR_SQL_CHIP),
                ChipSpec("LIKE '", "LIKE '", COLOR_SQL_CHIP),
                ChipSpec(".", ".", COLOR_AMBER),
            )
            3 -> listOf(
                ChipSpec("COUNT(*)", "COUNT(*) ", COLOR_FUNC_CHIP),
                ChipSpec("SUM(", "SUM(", COLOR_FUNC_CHIP),
                ChipSpec("AVG(", "AVG(", COLOR_FUNC_CHIP),
                ChipSpec("MIN(", "MIN(", COLOR_FUNC_CHIP),
                ChipSpec("MAX(", "MAX(", COLOR_FUNC_CHIP),
                ChipSpec("COALESCE(", "COALESCE(", COLOR_FUNC_CHIP),
                ChipSpec("NULLIF(", "NULLIF(", COLOR_FUNC_CHIP),
                ChipSpec("LOWER(", "LOWER(", COLOR_FUNC_CHIP),
                ChipSpec("BTRIM(", "BTRIM(", COLOR_FUNC_CHIP),
                ChipSpec("CASE WHEN", "CASE WHEN ", COLOR_FUNC_CHIP),
                ChipSpec("THEN", "THEN ", COLOR_FUNC_CHIP),
                ChipSpec("ELSE", "ELSE ", COLOR_FUNC_CHIP),
                ChipSpec("END", "END ", COLOR_FUNC_CHIP),
                ChipSpec("CREATE INDEX", "CREATE INDEX ", COLOR_TABLE_CHIP),
                ChipSpec("INCLUDE (", "INCLUDE (", COLOR_TABLE_CHIP),
                ChipSpec("DROP INDEX", "DROP INDEX ", COLOR_DANGER_CHIP),
                ChipSpec("EXPLAIN", "EXPLAIN (ANALYZE, BUFFERS) ", COLOR_CMD_CHIP),
                ChipSpec("BEGIN;", "BEGIN; ", COLOR_CMD_CHIP),
                ChipSpec("COMMIT;", "COMMIT;", COLOR_CMD_CHIP),
                ChipSpec("ROLLBACK;", "ROLLBACK;", COLOR_DANGER_CHIP),
            )
            else -> buildCommandChips()
        }

        populateWrappedChips(builderGridContainer, chips, chipHeightDp = if (builderSizeLevel >= 1) 38 else 33)
    }

    private fun buildSchemaChips(): List<ChipSpec> {
        val out = ArrayList<ChipSpec>()
        for (tbl in currentContext.tables) {
            out.add(ChipSpec("▤ $tbl", "$tbl ", COLOR_TABLE_CHIP))
        }
        for (col in currentContext.columns) {
            out.add(ChipSpec(col, "$col ", COLOR_AMBER))
        }
        if (out.isEmpty()) {
            out.add(ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true))
            out.add(ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true))
        }
        out.add(ChipSpec("*", "* ", COLOR_SQL_CHIP))
        out.add(ChipSpec(",", ", ", COLOR_SQL_CHIP))
        out.add(ChipSpec("AS", "AS ", COLOR_SQL_CHIP))
        out.add(ChipSpec(";", ";", COLOR_SQL_CHIP))
        return out
    }

    private fun buildCommandChips(): List<ChipSpec> = when (currentContext.mode) {
        TerminalContextParser.ScreenMode.DEVOURER -> listOf(
            ChipSpec("/atacar", "/atacar", COLOR_PHOSPHOR, immediate = true),
            ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/indices", "/indices", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true),
            ChipSpec("/reset", "/reset", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
            ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
        )
        TerminalContextParser.ScreenMode.CRONOS -> listOf(
            ChipSpec("a: ", "a: ", COLOR_PHOSPHOR),
            ChipSpec("b: ", "b: ", COLOR_CMD_CHIP),
            ChipSpec("/a", "/a", COLOR_PHOSPHOR, immediate = true),
            ChipSpec("/b", "/b", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/locks", "/locks", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/cancelar a", "/cancelar a", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/cancelar b", "/cancelar b", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/receitas", "/receitas", COLOR_AMBER, immediate = true),
            ChipSpec("/reset", "/reset", COLOR_DANGER_CHIP, immediate = true),
            ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
            ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
        )
        else -> listOf(
            ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true),
            ChipSpec("/checar", "/checar", COLOR_PHOSPHOR, immediate = true),
            ChipSpec("/explicacao", "/explicacao", COLOR_FUNC_CHIP, immediate = true),
            ChipSpec("/expandir", "/expandir", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/preencher", "/preencher", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/guia", "/guia", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/editor", "/editor", COLOR_CMD_CHIP, immediate = true),
            ChipSpec("/limpar", "/limpar", COLOR_AMBER, immediate = true),
            ChipSpec("/cena", "/cena", COLOR_TABLE_CHIP, immediate = true),
            ChipSpec("/comandos", "/comandos", COLOR_MUTED, immediate = true),
            ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
            ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
        )
    }

    private fun populateWrappedChips(container: LinearLayout, chips: List<ChipSpec>, chipHeightDp: Int = 31) {
        val availWidth = controlsPane.width.takeIf { it > 0 }
            ?: if (isLandscape()) (resources.displayMetrics.widthPixels * 0.42f).toInt() else resources.displayMetrics.widthPixels
        val maxRowWidthPx = (availWidth - dp(16)).coerceAtLeast(200)
        var currentRow = newChipRow()
        var usedWidth = 0
        container.addView(currentRow)

        for (spec in chips) {
            val btn = makeTouchChip(spec, heightDp = chipHeightDp)
            btn.measure(
                View.MeasureSpec.makeMeasureSpec(maxRowWidthPx, View.MeasureSpec.AT_MOST),
                View.MeasureSpec.makeMeasureSpec(dp(chipHeightDp), View.MeasureSpec.EXACTLY),
            )
            val needed = btn.measuredWidth + dp(5)
            if (usedWidth > 0 && usedWidth + needed > maxRowWidthPx) {
                currentRow = newChipRow()
                container.addView(currentRow)
                usedWidth = 0
            }
            currentRow.addView(btn)
            usedWidth += needed
        }
    }

    private fun newChipRow(): LinearLayout = LinearLayout(this).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT,
        ).apply { bottomMargin = dp(4) }
    }

    /**
     * Atualiza o Deck Inferior estilo Nintendo DS / 3DS / PSP:
     * - 100% visível sem scroll horizontal;
     * - Menu em grade tátil de 2 colunas;
     * - Mapa com D-Pad cruzado real + botões de ação A/B e seletor de grau 1/2/3;
     * - SQL / Cronos / Devorador com autocomplete ao vivo ou grade compacta de atalhos + tabelas.
     */
    private fun refreshContextDeck(force: Boolean = false) {
        val input = inputField.text?.toString().orEmpty()
        val cursor = inputField.selectionStart.coerceAtLeast(0)
        val (_, prefix) = TerminalContextParser.activePrefix(input, cursor)

        val key = "${currentContext.mode}|$prefix|${currentContext.menuOptions.joinToString(",")}|" +
            "${currentContext.tables.joinToString(",")}|${currentContext.columns.joinToString(",")}|" +
            "${currentContext.hasDevorador}|${currentContext.hasChefe}|${currentContext.hasLobo}|${isLandscape()}"
        if (!force && key == lastContextKey) return
        lastContextKey = key

        updateHingeLabel(prefix)
        contextDeckContainer.removeAllViews()

        // 1. Autocomplete ao vivo quando o jogador está digitando no SQL / Cronos / Devorador
        if (prefix.isNotEmpty() && (currentContext.mode == TerminalContextParser.ScreenMode.SQL ||
                currentContext.mode == TerminalContextParser.ScreenMode.CRONOS ||
                currentContext.mode == TerminalContextParser.ScreenMode.DEVOURER)
        ) {
            val suggestions = TerminalContextParser.autocomplete(currentContext, prefix).take(8)
            if (suggestions.isNotEmpty()) {
                val chips = suggestions.map { s ->
                    val color = when (s.kind) {
                        TerminalContextParser.TokenKind.TABLE -> COLOR_TABLE_CHIP
                        TerminalContextParser.TokenKind.COLUMN -> COLOR_AMBER
                        TerminalContextParser.TokenKind.KEYWORD -> COLOR_SQL_CHIP
                        TerminalContextParser.TokenKind.FUNCTION -> COLOR_FUNC_CHIP
                        TerminalContextParser.TokenKind.COMMAND -> COLOR_CMD_CHIP
                        TerminalContextParser.TokenKind.ACTION -> COLOR_ACTION_CHIP
                    }
                    val label = if (s.kind == TerminalContextParser.TokenKind.TABLE) "▤ ${s.label}" else s.label
                    ChipSpec(label, s.insertText, color, immediate = s.immediate, replacePrefix = !s.immediate)
                }
                populateWrappedChips(contextDeckContainer, chips, chipHeightDp = 31)
                return
            }
        }

        // 2. Deck tátil dedicado por tela (estilo DS / 3DS / PSP, ZERO scroll horizontal!)
        when (currentContext.mode) {
            TerminalContextParser.ScreenMode.MENU -> buildHandheldMenuDeck()
            TerminalContextParser.ScreenMode.MAP -> buildHandheldMapDeck()
            TerminalContextParser.ScreenMode.CREATIVE -> buildHandheldCreativeDeck()
            TerminalContextParser.ScreenMode.DEVOURER -> buildWrappedActionDeck(
                listOf(
                    ChipSpec("⚡ /atacar", "/atacar", COLOR_PHOSPHOR, immediate = true),
                    ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true),
                    ChipSpec("/indices", "/indices", COLOR_TABLE_CHIP, immediate = true),
                    ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true),
                    ChipSpec("CREATE INDEX", "CREATE INDEX ", COLOR_SQL_CHIP),
                    ChipSpec("DROP INDEX", "DROP INDEX ", COLOR_DANGER_CHIP),
                    ChipSpec("INCLUDE (", "INCLUDE (", COLOR_SQL_CHIP),
                    ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true),
                ) + currentContext.tables.take(2).map { ChipSpec("▤ $it", "$it ", COLOR_TABLE_CHIP) } +
                    currentContext.columns.take(4).map { ChipSpec(it, "$it ", COLOR_AMBER) },
            )
            TerminalContextParser.ScreenMode.CRONOS -> buildWrappedActionDeck(
                listOf(
                    ChipSpec("a:", "a: ", COLOR_PHOSPHOR),
                    ChipSpec("b:", "b: ", COLOR_CMD_CHIP),
                    ChipSpec("/locks", "/locks", COLOR_TABLE_CHIP, immediate = true),
                    ChipSpec("/receitas", "/receitas", COLOR_AMBER, immediate = true),
                    ChipSpec("BEGIN;", "BEGIN; ", COLOR_SQL_CHIP),
                    ChipSpec("COMMIT;", "COMMIT;", COLOR_SQL_CHIP),
                    ChipSpec("ROLLBACK;", "ROLLBACK;", COLOR_DANGER_CHIP),
                    ChipSpec("/cancelar a", "/cancelar a", COLOR_DANGER_CHIP, immediate = true),
                    ChipSpec("/cancelar b", "/cancelar b", COLOR_DANGER_CHIP, immediate = true),
                    ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true),
                ),
            )
            else -> buildSqlCompactDeck()
        }
    }

    private fun updateHingeLabel(prefix: String) {
        val (label, color) = when {
            prefix.isNotEmpty() -> "● AUTOCOMPLETE · TOQUE PARA INSERIR" to COLOR_PHOSPHOR
            currentContext.mode == TerminalContextParser.ScreenMode.MENU ->
                (if (currentContext.isEnglish) "● STATION · TOUCH DECK" else "● ESTAÇÃO · TOQUE PARA ESCOLHER") to COLOR_PHOSPHOR
            currentContext.mode == TerminalContextParser.ScreenMode.MAP ->
                (if (currentContext.isEnglish) "● VIGIL MAP · D-PAD + ACTIONS" else "● MAPA · D-PAD + AÇÕES") to COLOR_CMD_CHIP
            currentContext.mode == TerminalContextParser.ScreenMode.DEVOURER ->
                "● BOSS · O DEVORADOR DE MILISSEGUNDOS" to COLOR_DANGER_CHIP
            currentContext.mode == TerminalContextParser.ScreenMode.CRONOS ->
                "● CRONOS · SESSÕES SIMULTÂNEAS A | B" to COLOR_CMD_CHIP
            currentContext.mode == TerminalContextParser.ScreenMode.CREATIVE ->
                "● PASTO LIVRE · LABORATÓRIO CRIATIVO" to COLOR_AMBER
            currentContext.mode == TerminalContextParser.ScreenMode.SQL ->
                "● BANCADA SQL · ${currentContext.roomBadge.ifEmpty { "POSTGRESQL 17" }}" to COLOR_PHOSPHOR
            else -> "● TERMINAL PORTÁTIL · POSTGRESQL 17" to COLOR_MUTED
        }
        hingeModeLabel.text = label
        hingeModeLabel.setTextColor(color)
    }

    /**
     * Grade tátil de 2 colunas para a Estação de Vigília (estilo menu Nintendo DS / PSP).
     * Todas as opções ficam visíveis na tela sem scroll horizontal!
     */
    private fun buildHandheldMenuDeck() {
        val opts = currentContext.menuOptions
        if (opts.isNotEmpty()) {
            val cols = 2
            var i = 0
            while (i < opts.size) {
                val row = LinearLayout(this).apply {
                    orientation = LinearLayout.HORIZONTAL
                    layoutParams = LinearLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT,
                        ViewGroup.LayoutParams.WRAP_CONTENT,
                    ).apply { bottomMargin = dp(4) }
                }
                for (c in 0 until cols) {
                    val idx = i + c
                    if (idx < opts.size) {
                        val (num, label) = opts[idx]
                        val isPrimary = num == "1"
                        val isLocked = label.startsWith("🔒")
                        val accent = when {
                            isPrimary -> COLOR_PHOSPHOR
                            isLocked -> COLOR_MUTED
                            else -> COLOR_CMD_CHIP
                        }
                        val fill = if (isPrimary) Color.parseColor("#112E28") else COLOR_CHIP_BG
                        val btn = Button(this).apply {
                            text = "[$num] $label"
                            setTextColor(if (isPrimary) COLOR_PHOSPHOR else if (isLocked) COLOR_MUTED else COLOR_TEXT_BRIGHT)
                            typeface = if (isPrimary) monoBold else monoRegular
                            setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f)
                            isAllCaps = false
                            maxLines = 1
                            ellipsize = TextUtils.TruncateAt.END
                            gravity = Gravity.CENTER_VERTICAL or Gravity.START
                            minHeight = dp(33)
                            minimumHeight = dp(33)
                            setPadding(dp(8), 0, dp(8), 0)
                            background = roundedDrawable(fill, accent, dp(8))
                            layoutParams = LinearLayout.LayoutParams(0, dp(33), 1f).apply {
                                if (c == 0) marginEnd = dp(5)
                            }
                            setOnClickListener { sendLineToPty(num) }
                        }
                        row.addView(btn)
                    } else {
                        val spacer = View(this).apply {
                            layoutParams = LinearLayout.LayoutParams(0, dp(33), 1f)
                        }
                        row.addView(spacer)
                    }
                }
                contextDeckContainer.addView(row)
                i += cols
            }
        }

        // Rodapé rápido da Estação: Guia + Revisão + Enter
        val quickRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }
        val guideCmd = if (currentContext.isEnglish) "guide" else "guia"
        val reviewCmd = if (currentContext.isEnglish) "review" else "revisao"
        quickRow.addView(makeGridActionButton("📖 Caderno SQL", COLOR_CMD_CHIP, 1f) { sendLineToPty(guideCmd) })
        quickRow.addView(makeGridActionButton("🔁 Revisão", COLOR_AMBER, 1f) { sendLineToPty(reviewCmd) })
        quickRow.addView(makeGridActionButton("↵ Enter", COLOR_PHOSPHOR, 0.75f, lastInRow = true) { sendLineToPty("") })
        contextDeckContainer.addView(quickRow)
    }

    /**
     * Console portátil real para o Mapa da Vigília (D-Pad cruzado PSP/DS à esquerda + Ações à direita).
     */
    private fun buildHandheldMapDeck() {
        val deckRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }

        // Lado esquerdo: D-Pad cruzado 3x3 estilo Nintendo DS / PSP
        val dpadSize = dp(36)
        val dpadBox = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            gravity = Gravity.CENTER
            setPadding(dp(4), dp(2), dp(8), dp(2))
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }

        fun makeDpadCell(label: String?, accent: Int, fill: Int, cmd: String?): View {
            if (label == null || cmd == null) {
                return View(this).apply {
                    layoutParams = LinearLayout.LayoutParams(dpadSize, dpadSize).apply {
                        setMargins(dp(1), dp(1), dp(1), dp(1))
                    }
                }
            }
            return Button(this).apply {
                text = label
                setTextColor(accent)
                typeface = monoBold
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
                isAllCaps = false
                minWidth = 0
                minimumWidth = 0
                minHeight = 0
                minimumHeight = 0
                setPadding(0, 0, 0, 0)
                background = roundedDrawable(fill, accent, dp(8))
                layoutParams = LinearLayout.LayoutParams(dpadSize, dpadSize).apply {
                    setMargins(dp(1), dp(1), dp(1), dp(1))
                }
                setOnClickListener { sendLineToPty(cmd) }
            }
        }

        val r1 = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        r1.addView(makeDpadCell(null, 0, 0, null))
        r1.addView(makeDpadCell("▲", COLOR_CMD_CHIP, COLOR_CHIP_BG, "w"))
        r1.addView(makeDpadCell(null, 0, 0, null))
        dpadBox.addView(r1)

        val r2 = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        r2.addView(makeDpadCell("◀", COLOR_CMD_CHIP, COLOR_CHIP_BG, "a"))
        r2.addView(makeDpadCell("●", COLOR_LCD_BG, COLOR_PHOSPHOR, "e"))
        r2.addView(makeDpadCell("▶", COLOR_CMD_CHIP, COLOR_CHIP_BG, "d"))
        dpadBox.addView(r2)

        val r3 = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        r3.addView(makeDpadCell(null, 0, 0, null))
        r3.addView(makeDpadCell("▼", COLOR_CMD_CHIP, COLOR_CHIP_BG, "s"))
        r3.addView(makeDpadCell(null, 0, 0, null))
        dpadBox.addView(r3)

        deckRow.addView(dpadBox)

        // Lado direito: Botão A (Próxima), seletor de grau 1/2/3 e atalhos contextuais
        val actionsCol = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }

        val topActionRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            ).apply { bottomMargin = dp(4) }
        }
        val nextCmd = if (currentContext.isEnglish) "next" else "proxima"
        val nextLbl = if (currentContext.isEnglish) "⚡ NEXT" else "⚡ PRÓXIMA"
        val enterLbl = if (currentContext.isEnglish) "▶ ENTER" else "▶ ENTRAR"
        topActionRow.addView(makePrimaryPadButton(nextLbl, COLOR_PHOSPHOR, 1.25f) { sendLineToPty(nextCmd) })
        topActionRow.addView(makeGridActionButton(enterLbl, COLOR_TEXT_BRIGHT, 0.9f, lastInRow = true) { sendLineToPty("e") })
        actionsCol.addView(topActionRow)

        // Seletor de grau 1 / 2 / 3 (estilo abas de portátil)
        val tierRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            ).apply { bottomMargin = dp(4) }
        }
        tierRow.addView(makeGridActionButton("1 Vigília", COLOR_AMBER, 1f) { sendLineToPty("1") })
        tierRow.addView(makeGridActionButton("2 Eco", COLOR_AMBER, 1f) { sendLineToPty("2") })
        tierRow.addView(makeGridActionButton("3 Aurora", COLOR_AMBER, 1f, lastInRow = true) { sendLineToPty("3") })
        actionsCol.addView(tierRow)

        // Ações contextuais (Lobo / Chefe / Devorador / Guia / Atlas / Menu)
        val utilRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }
        if (currentContext.hasLobo) {
            utilRow.addView(makeGridActionButton("🐺 Lobo", COLOR_DANGER_CHIP, 1f) { sendLineToPty("lobo") })
        }
        if (currentContext.hasChefe) {
            utilRow.addView(makeGridActionButton("⚔ Chefe", COLOR_TABLE_CHIP, 1f) { sendLineToPty("chefe") })
        }
        if (currentContext.hasDevorador) {
            utilRow.addView(makeGridActionButton("★ Devor.", COLOR_TABLE_CHIP, 1f) { sendLineToPty("devorador") })
        }
        utilRow.addView(makeGridActionButton("📖 Guia", COLOR_CMD_CHIP, 1f) { sendLineToPty("guia") })
        utilRow.addView(makeGridActionButton("🗺 Atlas", COLOR_MUTED, 0.9f) { sendLineToPty("atlas") })
        utilRow.addView(makeGridActionButton("Menu", COLOR_MUTED, 0.8f, lastInRow = true) { sendLineToPty("menu") })
        actionsCol.addView(utilRow)

        deckRow.addView(actionsCol)
        contextDeckContainer.addView(deckRow)
    }

    private fun buildHandheldCreativeDeck() {
        val r1 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT).apply {
                bottomMargin = dp(4)
            }
        }
        r1.addView(makeGridActionButton("[1] Bancada", COLOR_PHOSPHOR, 1f) { sendLineToPty("1") })
        r1.addView(makeGridActionButton("[2] Criar desafio", COLOR_AMBER, 1f, lastInRow = true) { sendLineToPty("2") })
        contextDeckContainer.addView(r1)

        val r2 = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        r2.addView(makeGridActionButton("[3] Jogar", COLOR_CMD_CHIP, 1f) { sendLineToPty("3") })
        r2.addView(makeGridActionButton("[4] Remover", COLOR_DANGER_CHIP, 1f) { sendLineToPty("4") })
        r2.addView(makeGridActionButton("[5] Voltar", COLOR_MUTED, 0.9f, lastInRow = true) { sendLineToPty("5") })
        contextDeckContainer.addView(r2)
    }

    private fun buildSqlCompactDeck() {
        val chips = ArrayList<ChipSpec>()
        chips.add(ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true))
        chips.add(ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true))
        chips.add(ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true))
        chips.add(ChipSpec("/checar", "/checar", COLOR_PHOSPHOR, immediate = true))
        chips.add(ChipSpec("/limpar", "/limpar", COLOR_AMBER, immediate = true))
        chips.add(ChipSpec("/cena", "/cena", COLOR_TABLE_CHIP, immediate = true))
        chips.add(ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true))
        for (tbl in currentContext.tables.take(2)) {
            chips.add(ChipSpec("▤ $tbl", "$tbl ", COLOR_TABLE_CHIP))
        }
        for (col in currentContext.columns.take(4)) {
            chips.add(ChipSpec(col, "$col ", COLOR_AMBER))
        }
        if (currentContext.tables.isEmpty()) {
            chips.add(ChipSpec("SELECT", "SELECT ", COLOR_SQL_CHIP))
            chips.add(ChipSpec("FROM", "FROM ", COLOR_SQL_CHIP))
            chips.add(ChipSpec("WHERE", "WHERE ", COLOR_SQL_CHIP))
            chips.add(ChipSpec(";", ";", COLOR_AMBER))
        }
        buildWrappedActionDeck(chips)
    }

    private fun buildWrappedActionDeck(chips: List<ChipSpec>) {
        populateWrappedChips(contextDeckContainer, chips, chipHeightDp = 30)
    }

    private fun makePrimaryPadButton(label: String, bgColor: Int, weight: Float, onClick: () -> Unit): Button =
        Button(this).apply {
            text = label
            setTextColor(COLOR_LCD_BG)
            typeface = monoBold
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
            isAllCaps = false
            maxLines = 1
            minHeight = dp(33)
            minimumHeight = dp(33)
            setPadding(dp(6), 0, dp(6), 0)
            background = roundedDrawable(bgColor, bgColor, dp(8))
            layoutParams = LinearLayout.LayoutParams(0, dp(33), weight).apply {
                marginEnd = dp(4)
            }
            setOnClickListener { onClick() }
        }

    private fun makeGridActionButton(
        label: String,
        accent: Int,
        weight: Float,
        lastInRow: Boolean = false,
        onClick: () -> Unit,
    ): Button = Button(this).apply {
        text = label
        setTextColor(accent)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 10.5f)
        isAllCaps = false
        maxLines = 1
        ellipsize = TextUtils.TruncateAt.END
        minHeight = dp(32)
        minimumHeight = dp(32)
        setPadding(dp(5), 0, dp(5), 0)
        background = roundedDrawable(COLOR_CHIP_BG, accent, dp(8))
        layoutParams = LinearLayout.LayoutParams(0, dp(32), weight).apply {
            if (!lastInRow) marginEnd = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun showCommandSheet() {
        val entries: List<Pair<String, String>> = when (currentContext.mode) {
            TerminalContextParser.ScreenMode.MENU -> listOf(
                "1" to "Continuar / Novo jogo",
                "guia" to "Abrir o Caderno SQL (25 fichas + [B] Boas Práticas)",
                "revisao" to "Abrir revisão espaçada",
                "4" to "Estatísticas e conquistas",
            )
            TerminalContextParser.ScreenMode.MAP -> buildList {
                add("proxima" to "Seguir a história (próxima sala / chefe / lobo)")
                add("e" to "Entrar na sala selecionada")
                add("1" to "Selecionar grau 1 · Vigília")
                add("2" to "Selecionar grau 2 · Eco")
                add("3" to "Selecionar grau 3 · Aurora")
                add("chefe" to "Abrir confronto do chefe do distrito")
                add("devorador" to "Chefe secreto · O Devorador de Milissegundos")
                add("cronos" to "Cronos · Experimentos e bancada livre A/B")
                add("genesis" to "Gênesis · Campanha de modelagem")
                add("leviata" to "Leviatã · Índices, páginas e WAL")
                add("horizonte" to "Horizonte · Réplicas e NoSQL")
                add("apoteose" to "Apoteose · Cidade dos Sonhos")
                add("queries" to "Ovelhas Elétricas QUERIES")
                add("ctf" to "Ovelhas Elétricas Security / CTF")
                add("criativo" to "Pasto Livre · Modo Criativo (bancada + desafios custom)")
                add("limpar" to "Limpar a tela mantendo o mapa")
                add("cena" to "Repetir a arte do distrito atual")
                add("guia" to "Caderno SQL + [B] Boas Práticas SQL")
                add("atlas" to "Atlas das salas")
                add("conquistas" to "Ver conquistas")
                add("menu" to "Voltar ao menu principal")
            }
            TerminalContextParser.ScreenMode.DEVOURER -> listOf(
                "/atacar" to "Executar benchmark real (mediana de 5 rodadas)",
                "/plano" to "Ver EXPLAIN (ANALYZE, BUFFERS) da consulta alvo",
                "/indices" to "Listar índices atuais e tamanho em disco",
                "/esquema" to "Ver colunas e tipos da tabela",
                "/dados" to "Ver amostra de linhas da tabela",
                "/dica" to "Ver dica da fase atual (modo Normal)",
                "/reset" to "Reiniciar a fase atual",
                "/voltar" to "Voltar ao mapa",
            )
            TerminalContextParser.ScreenMode.CRONOS -> listOf(
                "/a" to "Alternar para Sessão A",
                "/b" to "Alternar para Sessão B",
                "/locks" to "Inspecionar bloqueios ativos (pg_stat_activity)",
                "/cancelar a" to "Cancelar consulta bloqueada na Sessão A",
                "/cancelar b" to "Cancelar consulta bloqueada na Sessão B",
                "/receitas" to "Ver receitas prontas (MVCC, Lock, Savepoint, Write Skew, Deadlock)",
                "/reset" to "Recriar esquema, tabela reserves e sessões A/B do zero",
                "/voltar" to "Voltar para Cronos",
            )
            else -> listOf(
                "/dados" to "Ver tabelas e amostra de linhas da sala",
                "/esquema" to "Ver colunas, tipos e chaves das tabelas",
                "/expandir" to "Alternar tabelas em fichas verticais (ideal no celular)",
                "/dica" to "Pedir dica progressiva (modo Normal)",
                "/checar" to "Validar o estado da bancada (DDL/DML/índices)",
                "/explicacao" to "Ver outras formas de resolver e trade-offs (após concluir)",
                "/limpar" to "Limpar a tela mantendo resumo da sala",
                "/cena" to "Repetir a arte e a fala da lição atual",
                "/preencher" to "Preencher lacunas do exercício (quando disponível)",
                "/plano" to "Ver EXPLAIN da consulta de referência",
                "/guia" to "Abrir o Caderno SQL sem sair da sala",
                "/editor" to "Abrir editor multilinha do jogo",
                "/voltar" to "Voltar ao mapa",
            )
        }

        val allEntries = entries + listOf(
            ACTION_MULTILINE_EDITOR to "Abrir editor SQL expandido (multilinha)",
            ACTION_EXPORT_SAVE to "Exportar backup completo das jornadas (.zip)",
            ACTION_IMPORT_SAVE to "Importar backup (.zip ou .ovelhas-save)",
        )

        val labels = allEntries.map { (cmd, desc) ->
            when (cmd) {
                ACTION_MULTILINE_EDITOR -> "⤢ Editor SQL  —  $desc"
                ACTION_EXPORT_SAVE -> "💾 Exportar backup  —  $desc"
                ACTION_IMPORT_SAVE -> "📂 Importar backup  —  $desc"
                else -> "$cmd  —  $desc"
            }
        }.toTypedArray()

        AlertDialog.Builder(this)
            .setTitle("Comandos da tela atual")
            .setItems(labels) { _, which ->
                when (val cmd = allEntries[which].first) {
                    ACTION_MULTILINE_EDITOR -> showMultilineEditor()
                    ACTION_EXPORT_SAVE -> launchExportSave()
                    ACTION_IMPORT_SAVE -> launchImportSave()
                    else -> sendLineToPty(cmd)
                }
            }
            .setNegativeButton(R.string.cancel, null)
            .show()
    }

    private fun showMultilineEditor() {
        val editor = EditText(this).apply {
            setText(inputField.text?.toString().orEmpty())
            setSelection(text.length)
            typeface = monoRegular
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            setTextColor(COLOR_TEXT_BRIGHT)
            setHintTextColor(COLOR_MUTED)
            hint = "Escreva SQL multilinha (termine com ; para enviar no modo auto)..."
            setBackgroundColor(COLOR_LCD_BG)
            setPadding(dp(12), dp(12), dp(12), dp(12))
            gravity = Gravity.TOP or Gravity.START
            minLines = 7
            maxLines = 14
            isVerticalScrollBarEnabled = true
            inputType = InputType.TYPE_CLASS_TEXT or
                InputType.TYPE_TEXT_FLAG_MULTI_LINE or
                InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
        }
        AlertDialog.Builder(this)
            .setTitle("Editor SQL multilinha")
            .setView(editor)
            .setPositiveButton("Enviar") { _, _ ->
                val rawSql = JourneyBackup.normalizeTerminalSql(editor.text?.toString().orEmpty())
                inputField.setText("")
                if (rawSql.trim().isNotEmpty()) {
                    commandHistory.add(rawSql)
                    if (commandHistory.size > 160) commandHistory.removeAt(0)
                    historyIndex = commandHistory.size
                }
                sendLineToPty(rawSql)
            }
            .setNeutralButton("Aplicar no campo") { _, _ ->
                val sql = JourneyBackup.normalizeTerminalSql(editor.text?.toString().orEmpty())
                inputField.setText(sql)
                inputField.setSelection(sql.length)
            }
            .setNegativeButton(R.string.cancel, null)
            .show()
    }

    @Suppress("DEPRECATION")
    private fun launchExportSave() {
        val saveDir = File(runtime.workDirPath)
        if (!JourneyBackup.hasBackupableData(saveDir)) {
            Toast.makeText(this, "Nenhuma jornada ou desafio encontrado ainda para exportar.", Toast.LENGTH_LONG).show()
            return
        }
        val intent = Intent(Intent.ACTION_CREATE_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "application/zip"
            putExtra(Intent.EXTRA_TITLE, "ovelhas-jornadas-backup.zip")
        }
        runCatching {
            startActivityForResult(intent, REQ_EXPORT_SAVE)
        }.onFailure {
            Toast.makeText(this, "Não foi possível abrir o seletor de arquivos.", Toast.LENGTH_LONG).show()
        }
    }

    @Suppress("DEPRECATION")
    private fun launchImportSave() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "*/*"
        }
        runCatching {
            startActivityForResult(intent, REQ_IMPORT_SAVE)
        }.onFailure {
            Toast.makeText(this, "Não foi possível abrir o seletor de arquivos.", Toast.LENGTH_LONG).show()
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK) return
        val uri: Uri = data?.data ?: return
        when (requestCode) {
            REQ_EXPORT_SAVE -> handleExportSave(uri)
            REQ_IMPORT_SAVE -> handleImportSave(uri)
        }
    }

    private fun handleExportSave(uri: Uri) {
        val saveDir = File(runtime.workDirPath)
        ptyWriteExecutor.execute {
            val result = runCatching {
                contentResolver.openOutputStream(uri, "wt")?.use { out ->
                    JourneyBackup.exportToZip(saveDir, out)
                } ?: throw IllegalStateException("Destino inacessível.")
            }
            uiHandler.post {
                if (destroyed.get()) return@post
                if (result.isSuccess) {
                    val count = result.getOrDefault(0)
                    Toast.makeText(
                        this,
                        "Backup completo exportado ($count arquivo(s): jornadas, idioma e desafios).",
                        Toast.LENGTH_LONG,
                    ).show()
                } else {
                    Toast.makeText(this, "Falha ao exportar backup: ${result.exceptionOrNull()?.message}", Toast.LENGTH_LONG).show()
                }
            }
        }
    }

    private fun handleImportSave(uri: Uri) {
        val saveDir = File(runtime.workDirPath)
        lifecycleExecutor.execute {
            if (destroyed.get()) return@execute
            var gameStopped = false
            val result = runCatching {
                val validator = runtime.createEngineValidator { destroyed.get() }
                contentResolver.openInputStream(uri)?.use { input ->
                    val imported = JourneyBackup.importFromStream(
                        saveDir = saveDir,
                        input = input,
                        validator = validator,
                        beforeSwap = {
                            sessionSeq.incrementAndGet()
                            stopGameProcess()
                            gameStopped = true
                        },
                    )
                    PtyBridge.nativeChmod(saveDir.absolutePath, 0b111_000_000)
                    imported
                } ?: throw IllegalStateException("Arquivo inacessível.")
            }
            uiHandler.post {
                if (destroyed.get()) return@post
                if (result.isSuccess) {
                    val info = result.getOrThrow()
                    val msg = if (info.isFullArchive) {
                        "Backup completo validado e importado (${info.fileCount} arquivo(s))! Reiniciando…"
                    } else {
                        "Save validado e importado! Reiniciando a sessão…"
                    }
                    Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
                    startSession()
                } else {
                    Toast.makeText(
                        this,
                        "Backup rejeitado (seus dados originais foram preservados): ${result.exceptionOrNull()?.message}",
                        Toast.LENGTH_LONG,
                    ).show()
                    if (gameStopped) {
                        startSession()
                    }
                }
            }
        }
    }

    private fun startSession() {
        if (destroyed.get()) return
        val currentSession = sessionSeq.incrementAndGet()
        setStatus(getString(R.string.status_starting), COLOR_AMBER)
        terminalBuffer.clear()
        appendSystemMessage("== Ovelhas Elétricas Sonham com SQL? ==\n")
        appendSystemMessage("Console portátil offline · PostgreSQL 17 em socket Unix 0700.\n\n")

        lifecycleExecutor.execute {
            val isStale = { sessionSeq.get() != currentSession || destroyed.get() }
            if (isStale()) return@execute
            try {
                stopGameProcess()
                if (isStale()) return@execute

                runtime.start(
                    onProgress = { msg ->
                        if (!isStale()) {
                            appendSystemMessage("  • $msg\n")
                        }
                    },
                    isCancelled = isStale,
                )
                if (isStale()) {
                    runCatching { runtime.stop() }
                    return@execute
                }

                val cols = estimateColumns()
                lastMeasuredCols = cols
                val envList = runtime.gameEnvironment().entries.map { "${it.key}=${it.value}" }.toTypedArray()
                val argv = arrayOf(runtime.gameExecutablePath)
                val spawned = PtyBridge.nativeSpawnPty(
                    runtime.gameExecutablePath,
                    argv,
                    envList,
                    runtime.workDirPath,
                    cols,
                    28,
                ) ?: throw IllegalStateException("Não foi possível criar PTY nativo para o jogo.")

                val session = PtySession(fd = spawned[0], pid = spawned[1])
                if (isStale()) {
                    PtyBridge.nativeSignalGroup(session.pid, PtyBridge.SIGKILL)
                    PtyBridge.nativeWaitPid(session.pid)
                    session.closeFdOnce()
                    return@execute
                }
                synchronized(ptyLock) {
                    activeSession = session
                }

                uiHandler.post {
                    if (!isStale()) {
                        setStatus(getString(R.string.status_ready), COLOR_PHOSPHOR)
                        terminalBuffer.clear()
                        updatePtySizeAndRerender()
                    }
                }

                startPtyReader(currentSession, session)
            } catch (_: SubprocessRunner.SubprocessCancelledException) {
                // Cancelamento esperado durante reinicialização rápida ou onDestroy.
            } catch (t: Throwable) {
                if (!isStale()) {
                    appendSystemMessage("\n[ERRO] ${t.message ?: t.javaClass.simpleName}\n")
                    appendSystemMessage("Toque em ↻ no topo para tentar novamente.\n")
                    uiHandler.post {
                        if (!isStale()) {
                            setStatus(getString(R.string.status_error), COLOR_ERROR)
                        }
                    }
                }
            }
        }
    }

    private fun startPtyReader(expectedSession: Int, session: PtySession) {
        val thread = Thread({
            val raw = ByteArray(4096)
            val decoder = StandardCharsets.UTF_8.newDecoder()
                .onMalformedInput(CodingErrorAction.REPLACE)
                .onUnmappableCharacter(CodingErrorAction.REPLACE)
            var pending = ByteArray(0)
            val charBuf = CharBuffer.allocate(4096)
            var exitCode = -1

            try {
                while (!session.closing.get() && sessionSeq.get() == expectedSession) {
                    val n = PtyBridge.nativeRead(session.fd, raw)
                    if (n == PTY_READ_TIMEOUT) continue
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
            } finally {
                exitCode = PtyBridge.nativeWaitPid(session.pid)
                session.closeFdOnce()
                synchronized(ptyLock) {
                    if (activeSession === session) {
                        activeSession = null
                    }
                }
            }

            if (!session.closing.get() && !destroyed.get() && sessionSeq.get() == expectedSession) {
                appendSystemMessage("\n\n[Sessão encerrada (código $exitCode). Toque em ↻ para jogar novamente.]\n")
                uiHandler.post {
                    if (!destroyed.get() && sessionSeq.get() == expectedSession) {
                        setStatus(getString(R.string.status_stopped), COLOR_MUTED)
                    }
                }
            }
        }, "pty-reader-$expectedSession").apply {
            isDaemon = true
        }
        session.readerThread = thread
        thread.start()
    }

    private fun stopGameProcess() {
        val session = synchronized(ptyLock) {
            val s = activeSession
            activeSession = null
            s?.closing?.set(true)
            s
        } ?: return

        if (session.pid > 0) {
            PtyBridge.nativeSignalGroup(session.pid, PtyBridge.SIGTERM)
        }

        val reader = session.readerThread
        if (reader != null) {
            try {
                reader.join(1500)
                if (reader.isAlive && session.pid > 0) {
                    PtyBridge.nativeSignalGroup(session.pid, PtyBridge.SIGKILL)
                    reader.join(1500)
                }
            } catch (_: InterruptedException) {
                if (session.pid > 0) {
                    PtyBridge.nativeSignalGroup(session.pid, PtyBridge.SIGKILL)
                }
                Thread.currentThread().interrupt()
            }
        } else {
            if (session.pid > 0) {
                PtyBridge.nativeSignalGroup(session.pid, PtyBridge.SIGKILL)
                PtyBridge.nativeWaitPid(session.pid)
            }
            session.closeFdOnce()
        }
    }

    private fun submitCurrentInput() {
        val text = JourneyBackup.normalizeTerminalSql(inputField.text?.toString() ?: "")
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
        if (destroyed.get()) return
        val normalized = JourneyBackup.normalizeTerminalSql(line)
        val session = synchronized(ptyLock) { activeSession } ?: return
        val bytes = (normalized + "\n").toByteArray(StandardCharsets.UTF_8)
        runCatching {
            ptyWriteExecutor.execute {
                session.write(bytes)
            }
        }
    }

    private fun sendCtrlC() {
        if (destroyed.get()) return
        val session = synchronized(ptyLock) { activeSession } ?: return
        runCatching {
            ptyWriteExecutor.execute {
                session.sendInterrupt()
            }
        }
    }

    private fun insertAtCursor(snippet: String, replaceActivePrefix: Boolean = false) {
        val editable = inputField.text ?: return
        val start = inputField.selectionStart.coerceAtLeast(0)
        val end = inputField.selectionEnd.coerceAtLeast(0)
        val lo = minOf(start, end)
        val hi = maxOf(start, end)
        if (replaceActivePrefix) {
            val (prefixStart, _) = TerminalContextParser.activePrefix(editable.toString(), lo)
            editable.replace(prefixStart, hi, snippet)
            inputField.setSelection((prefixStart + snippet.length).coerceAtMost(editable.length))
        } else {
            editable.replace(lo, hi, snippet)
            inputField.setSelection((lo + snippet.length).coerceAtMost(editable.length))
        }
        inputField.requestFocus()
    }

    private fun deleteLastToken() {
        val editable = inputField.text ?: return
        if (editable.isEmpty()) return
        var pos = inputField.selectionStart.coerceIn(0, editable.length)
        if (pos == 0) pos = editable.length
        var start = pos
        while (start > 0 && editable[start - 1].isWhitespace()) start -= 1
        while (start > 0 && !editable[start - 1].isWhitespace()) start -= 1
        editable.delete(start, pos)
        inputField.setSelection(start.coerceAtMost(editable.length))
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
        fontSizeSp = (fontSizeSp + deltaSp).coerceIn(8.5f, 17.5f)
        terminalView.setTextSize(TypedValue.COMPLEX_UNIT_SP, fontSizeSp)
        terminalView.post { updatePtySizeAndRerender() }
    }

    private fun estimateColumns(): Int {
        val viewWidth = terminalView.width.takeIf { it > 0 }
            ?: scrollView.width.takeIf { it > 0 }
            ?: (resources.displayMetrics.widthPixels - dp(20))
        val pad = terminalView.paddingLeft + terminalView.paddingRight
        val usablePx = (viewWidth - pad).coerceAtLeast(140)
        val charWidth = terminalView.paint.measureText("M").takeIf { it > 0f } ?: dp(7).toFloat()
        // Desconta 1 coluna de folga para evitar qualquer wrap duplicado pelo TextView.
        return ((usablePx / charWidth).toInt() - 1).coerceIn(30, 92)
    }

    private fun updatePtySizeAndRerender() {
        if (destroyed.get()) return
        val cols = estimateColumns()
        lastMeasuredCols = cols
        val session = synchronized(ptyLock) { activeSession }
        if (session != null) {
            runCatching {
                ptyWriteExecutor.execute {
                    session.resize(cols, 28)
                }
            }
        }
        scheduleRender()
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
            val cols = estimateColumns()
            lastMeasuredCols = cols
            val rendered = terminalBuffer.render(maxCols = cols)
            terminalView.text = rendered
            val newCtx = TerminalContextParser.parse(terminalBuffer.recentPlainLines(80))
            val schemaChanged = newCtx.tables != currentContext.tables || newCtx.columns != currentContext.columns ||
                newCtx.mode != currentContext.mode
            currentContext = newCtx
            bannerView.mode = newCtx.mode
            bannerView.mood = newCtx.mood
            bannerView.roomBadge = newCtx.roomBadge
            bannerView.progressBadge = newCtx.progressBadge
            refreshContextDeck(force = false)
            if (builderVisible && schemaChanged) {
                rebuildBuilderTabs()
                rebuildBuilderGrid()
            }
            scrollView.post { scrollView.fullScroll(View.FOCUS_DOWN) }
        }, 28L)
    }

    private fun setStatus(text: String, dotColor: Int) {
        statusLabel.text = text
        statusDot.background = circleDrawable(dotColor)
    }

    private fun makeBarButton(label: String, textColor: Int, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(textColor)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
        isAllCaps = false
        minWidth = dp(32)
        minimumWidth = dp(32)
        minHeight = dp(29)
        minimumHeight = dp(29)
        setPadding(dp(6), 0, dp(6), 0)
        background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(7))
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            dp(29),
        ).apply {
            marginStart = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeSmallActionButton(label: String, textColor: Int, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(textColor)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
        isAllCaps = false
        minWidth = dp(32)
        minimumWidth = dp(32)
        minHeight = dp(40)
        minimumHeight = dp(40)
        setPadding(dp(4), 0, dp(4), 0)
        background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(8))
        layoutParams = LinearLayout.LayoutParams(dp(32), dp(40)).apply {
            marginEnd = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeFooterButton(label: String, accent: Int, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(accent)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
        isAllCaps = false
        minHeight = dp(33)
        minimumHeight = dp(33)
        setPadding(dp(6), 0, dp(6), 0)
        background = roundedDrawable(COLOR_CHIP_BG, accent, dp(8))
        layoutParams = LinearLayout.LayoutParams(0, dp(33), 1f).apply {
            marginEnd = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeTouchChip(spec: ChipSpec, heightDp: Int): Button = Button(this).apply {
        text = spec.label
        setTextColor(spec.accentColor)
        typeface = monoRegular
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
        isAllCaps = false
        minWidth = dp(32)
        minimumWidth = dp(32)
        minHeight = dp(heightDp)
        minimumHeight = dp(heightDp)
        setPadding(dp(8), 0, dp(8), 0)
        background = roundedDrawable(COLOR_CHIP_BG, spec.accentColor, dp(7))
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            dp(heightDp),
        ).apply {
            marginEnd = dp(5)
        }
        setOnClickListener {
            when {
                spec.isInterrupt -> sendCtrlC()
                spec.immediate -> sendLineToPty(spec.payload)
                else -> insertAtCursor(spec.payload, replaceActivePrefix = spec.replacePrefix)
            }
        }
    }

    private fun makeDivider(color: Int = COLOR_BORDER): View = View(this).apply {
        setBackgroundColor(color)
        layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 1)
    }

    private fun roundedDrawable(
        fill: Int,
        stroke: Int,
        radiusPx: Int,
        strokePx: Int = 1,
    ): GradientDrawable = GradientDrawable().apply {
        shape = GradientDrawable.RECTANGLE
        setColor(fill)
        setStroke(strokePx, stroke)
        cornerRadius = radiusPx.toFloat()
    }

    private fun circleDrawable(color: Int): GradientDrawable = GradientDrawable().apply {
        shape = GradientDrawable.OVAL
        setColor(color)
    }

    private fun dp(value: Int): Int =
        TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value.toFloat(), resources.displayMetrics).toInt()

    companion object {
        private const val REQ_EXPORT_SAVE = 4101
        private const val REQ_IMPORT_SAVE = 4102
        private const val PTY_READ_TIMEOUT = -2
        private const val ACTION_MULTILINE_EDITOR = "__action_multiline_editor__"
        private const val ACTION_EXPORT_SAVE = "__action_export_save__"
        private const val ACTION_IMPORT_SAVE = "__action_import_save__"

        private val COLOR_CHASSIS = Color.parseColor("#0B111E")
        private val COLOR_LCD_BG = Color.parseColor("#060B12")
        private val COLOR_BEZEL_BORDER = Color.parseColor("#2A4163")
        private val COLOR_HINGE = Color.parseColor("#111B2E")
        private val COLOR_DECK_BG = Color.parseColor("#0E1626")
        private val COLOR_DRAWER_BG = Color.parseColor("#0B1322")
        private val COLOR_INPUT_BAR = Color.parseColor("#101A2C")
        private val COLOR_CHIP_BG = Color.parseColor("#16233A")
        private val COLOR_BORDER = Color.parseColor("#263A58")
        private val COLOR_TEXT = Color.parseColor("#DCE8F5")
        private val COLOR_TEXT_BRIGHT = Color.parseColor("#F8FAFC")
        private val COLOR_MUTED = Color.parseColor("#879CB5")
        private val COLOR_PHOSPHOR = Color.parseColor("#2EF2A5")
        private val COLOR_AMBER = Color.parseColor("#FBBF24")
        private val COLOR_ERROR = Color.parseColor("#F87171")
        private val COLOR_SQL_CHIP = Color.parseColor("#2EF2A5")
        private val COLOR_CMD_CHIP = Color.parseColor("#38BDF8")
        private val COLOR_TABLE_CHIP = Color.parseColor("#C084FC")
        private val COLOR_FUNC_CHIP = Color.parseColor("#60A5FA")
        private val COLOR_ACTION_CHIP = Color.parseColor("#FBBF24")
        private val COLOR_DANGER_CHIP = Color.parseColor("#F87171")
    }
}
