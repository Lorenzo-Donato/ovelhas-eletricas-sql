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
import android.widget.HorizontalScrollView
import android.widget.ImageView
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import java.io.ByteArrayOutputStream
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
    private val ioExecutor = Executors.newSingleThreadExecutor()
    private val renderPending = AtomicBoolean(false)
    private val sessionSeq = AtomicInteger(0)

    private lateinit var monoRegular: Typeface
    private lateinit var monoBold: Typeface
    private lateinit var terminalBuffer: AnsiTerminalBuffer
    private lateinit var runtime: PostgresRuntime

    private lateinit var statusDot: View
    private lateinit var statusLabel: TextView
    private lateinit var bannerView: ElectricSheepBannerView
    private lateinit var bannerToggleButton: Button
    private lateinit var wrapButton: Button
    private lateinit var contentHost: LinearLayout
    private lateinit var terminalPane: LinearLayout
    private lateinit var splitDivider: View
    private lateinit var controlsPane: LinearLayout
    private lateinit var scrollView: ScrollView
    private lateinit var hScrollView: HorizontalScrollView
    private lateinit var terminalView: TextView
    private lateinit var contextChipRow: LinearLayout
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
    private var horizontalScrollMode: Boolean = false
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
            updatePtySize()
            if (builderVisible) rebuildBuilderGrid()
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        sessionSeq.incrementAndGet()
        stopGameProcess()
        runtime.stop()
        ioExecutor.shutdownNow()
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
        // Ajusta a fonte inicial para caber ~56 colunas reais monoespaçadas na largura do celular
        // (evita quebrar a arte da ovelha pulando, o mapa [@A]--[#B]--[#C] e o HUD do Devorador).
        val dm = resources.displayMetrics
        val widthDp = dm.widthPixels / dm.density
        val usableDp = (widthDp - 24f).coerceAtLeast(280f)
        // JetBrains Mono tem razão largura/altura ≈ 0.60
        val idealSp = usableDp / (56f * 0.605f)
        return idealSp.coerceIn(9.5f, 13.0f)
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

        // 1. Barra superior: ícone SVG da ovelha elétrica, status do PG 17, Animação (⚡), Comandos (☰), Rolagem (↔), Zoom (A-/A+), Reiniciar (↻).
        val topBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_BAR)
            setPadding(dp(8), dp(6), dp(8), dp(6))
        }

        val sheepIcon = ImageView(this).apply {
            setImageResource(R.drawable.ic_electric_sheep)
            layoutParams = LinearLayout.LayoutParams(dp(20), dp(20)).apply {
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
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
            typeface = monoRegular
            maxLines = 1
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        }
        topBar.addView(statusLabel)

        bannerToggleButton = makeBarButton("⚡", COLOR_PHOSPHOR) { toggleBanner() }
        topBar.addView(bannerToggleButton)
        topBar.addView(makeBarButton("☰", COLOR_CMD_CHIP) { showCommandSheet() })
        wrapButton = makeBarButton("↔", COLOR_MUTED) { toggleHorizontalScroll() }
        topBar.addView(wrapButton)
        topBar.addView(makeBarButton("A-", COLOR_TEXT) { adjustFontSize(-1.0f) })
        topBar.addView(makeBarButton("A+", COLOR_TEXT) { adjustFontSize(+1.0f) })
        topBar.addView(makeBarButton("↻", COLOR_AMBER) { confirmRestart() })
        root.addView(topBar)

        // Faixa animada pixel art + vetorial (ovelha elétrica saltando a cerca neon).
        bannerView = ElectricSheepBannerView(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(40),
            )
            setOnClickListener { toggleBanner() }
        }
        root.addView(bannerView)
        root.addView(makeDivider())

        // Container principal reativo: empilhado no modo Retrato e dividido lado a lado no modo Paisagem (horizontal).
        contentHost = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
        }

        // 2. Painel do Terminal fósforo com JetBrains Mono NL.
        terminalPane = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_BG)
        }

        terminalView = TextView(this).apply {
            typeface = monoRegular
            setTextColor(COLOR_TEXT)
            setTextSize(TypedValue.COMPLEX_UNIT_SP, fontSizeSp)
            setLineSpacing(dp(1).toFloat(), 1.08f)
            setPadding(dp(10), dp(8), dp(10), dp(14))
            setTextIsSelectable(true)
            setHorizontallyScrolling(false)
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
        }

        hScrollView = HorizontalScrollView(this).apply {
            isFillViewport = true
            isHorizontalScrollBarEnabled = true
            setBackgroundColor(COLOR_BG)
            layoutParams = ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
            addView(terminalView)
        }

        scrollView = ScrollView(this).apply {
            isFillViewport = true
            setBackgroundColor(COLOR_BG)
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
            addView(hScrollView)
        }
        terminalPane.addView(scrollView)
        contentHost.addView(terminalPane)

        splitDivider = makeDivider()
        contentHost.addView(splitDivider)

        // 3. Painel de controles: faixa contextual + painel expansível "Montar SQL" + barra de entrada.
        controlsPane = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_BAR)
        }

        val contextStrip = HorizontalScrollView(this).apply {
            isHorizontalScrollBarEnabled = false
            setBackgroundColor(COLOR_BAR)
            setPadding(dp(6), dp(5), dp(6), dp(5))
        }
        contextChipRow = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
        }
        contextStrip.addView(contextChipRow)
        controlsPane.addView(contextStrip)

        builderDrawer = buildSqlBuilderDrawer()
        builderDrawer.visibility = View.GONE
        controlsPane.addView(builderDrawer)

        controlsPane.addView(makeDivider())

        // 5. Barra de entrada SQL confortável: [SQL] [↑] [↓] [EditText] [↵]
        val inputBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_INPUT_BAR)
            setPadding(dp(6), dp(6), dp(6), dp(6))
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
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f)
            inputType = InputType.TYPE_CLASS_TEXT or
                InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS or
                InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
            imeOptions = EditorInfo.IME_ACTION_SEND or EditorInfo.IME_FLAG_NO_EXTRACT_UI
            maxLines = 6
            isVerticalScrollBarEnabled = true
            minHeight = dp(40)
            setPadding(dp(10), dp(6), dp(10), dp(6))
            background = roundedDrawable(COLOR_BG, COLOR_BORDER, dp(8))
            layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f).apply {
                marginStart = dp(3)
                marginEnd = dp(6)
            }
            addTextChangedListener(object : TextWatcher {
                override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}
                override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {}
                override fun afterTextChanged(s: Editable?) {
                    refreshContextBar(force = true)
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
            setTextColor(COLOR_BG)
            typeface = monoBold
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

        controlsPane.addView(inputBar)
        contentHost.addView(controlsPane)
        root.addView(contentHost)
        applyOrientationLayout(resources.configuration.orientation)
        refreshContextBar(force = true)
        return root
    }

    private fun isLandscape(orientation: Int = resources.configuration.orientation): Boolean =
        orientation == Configuration.ORIENTATION_LANDSCAPE

    private fun applyOrientationLayout(orientation: Int) {
        val landscape = isLandscape(orientation)
        contentHost.orientation = if (landscape) LinearLayout.HORIZONTAL else LinearLayout.VERTICAL

        if (landscape) {
            terminalPane.layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1.32f)
            splitDivider.layoutParams = LinearLayout.LayoutParams(1, ViewGroup.LayoutParams.MATCH_PARENT)
            controlsPane.layoutParams = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1.0f)
            bannerView.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(30))
            // Em paisagem, o painel SQL já fica visível confortavelmente à direita!
            if (!builderVisible) {
                builderVisible = true
                builderDrawer.visibility = View.VISIBLE
                builderToggleButton.background = roundedDrawable(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(7))
                builderToggleButton.setTextColor(COLOR_BG)
                rebuildBuilderTabs()
                rebuildBuilderGrid()
            }
        } else {
            terminalPane.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f)
            splitDivider.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 1)
            controlsPane.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            bannerView.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(40))
        }
        applyBuilderHeight()
        contentHost.requestLayout()
    }

    private fun toggleBanner() {
        bannerVisible = !bannerVisible
        bannerView.visibility = if (bannerVisible) View.VISIBLE else View.GONE
        bannerToggleButton.setTextColor(if (bannerVisible) COLOR_PHOSPHOR else COLOR_MUTED)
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
                topMargin = dp(6)
                bottomMargin = dp(6)
            }
            builderSizeButton.text = if (builderSizeLevel == 0) "⇕ Normal" else "⇕ Grande"
        } else {
            val targetDp = when (builderSizeLevel) {
                1 -> 252
                2 -> 346
                else -> 164
            }
            builderDrawer.layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT,
            )
            builderGridScroll.layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(targetDp),
            ).apply {
                topMargin = dp(6)
                bottomMargin = dp(6)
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
                dp(164),
            ).apply {
                topMargin = dp(6)
                bottomMargin = dp(6)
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
            dp(7),
        )
        builderToggleButton.setTextColor(if (show) COLOR_BG else COLOR_PHOSPHOR)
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
                setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
                isAllCaps = false
                setTextColor(if (selected) COLOR_BG else COLOR_TEXT)
                minHeight = dp(30)
                minimumHeight = dp(30)
                setPadding(dp(10), 0, dp(10), 0)
                background = roundedDrawable(
                    if (selected) COLOR_PHOSPHOR else COLOR_CHIP_BG,
                    if (selected) COLOR_PHOSPHOR else COLOR_BORDER,
                    dp(14),
                )
                layoutParams = LinearLayout.LayoutParams(
                    ViewGroup.LayoutParams.WRAP_CONTENT,
                    dp(30),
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

        populateWrappedChips(builderGridContainer, chips)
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

    private fun populateWrappedChips(container: LinearLayout, chips: List<ChipSpec>) {
        val availWidth = controlsPane.width.takeIf { it > 0 }
            ?: if (isLandscape()) (resources.displayMetrics.widthPixels * 0.42f).toInt() else resources.displayMetrics.widthPixels
        val maxRowWidthPx = (availWidth - dp(24)).coerceAtLeast(220)
        val chipHeightDp = if (builderSizeLevel >= 1) 39 else 34
        var currentRow = newChipRow()
        var usedWidth = 0
        container.addView(currentRow)

        for (spec in chips) {
            val btn = makeTouchChip(spec, heightDp = chipHeightDp)
            btn.measure(
                View.MeasureSpec.makeMeasureSpec(maxRowWidthPx, View.MeasureSpec.AT_MOST),
                View.MeasureSpec.makeMeasureSpec(dp(chipHeightDp), View.MeasureSpec.EXACTLY),
            )
            val needed = btn.measuredWidth + dp(6)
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
        ).apply { bottomMargin = dp(6) }
    }

    private fun refreshContextBar(force: Boolean = false) {
        val input = inputField.text?.toString().orEmpty()
        val cursor = inputField.selectionStart.coerceAtLeast(0)
        val (_, prefix) = TerminalContextParser.activePrefix(input, cursor)

        val key = "${currentContext.mode}|$prefix|${currentContext.menuOptions.size}|" +
            "${currentContext.tables.joinToString(",")}|${currentContext.columns.joinToString(",")}|" +
            "${currentContext.hasDevorador}|${currentContext.hasChefe}|${currentContext.hasLobo}"
        if (!force && key == lastContextKey) return
        lastContextKey = key

        val chips = ArrayList<ChipSpec>()
        // 1. Se o jogador está digitando no SQL/Cronos/Devorador, mostra autocomplete ao vivo!
        if (prefix.isNotEmpty() && (currentContext.mode == TerminalContextParser.ScreenMode.SQL ||
                currentContext.mode == TerminalContextParser.ScreenMode.CRONOS ||
                currentContext.mode == TerminalContextParser.ScreenMode.DEVOURER)
        ) {
            val suggestions = TerminalContextParser.autocomplete(currentContext, prefix)
            for (s in suggestions) {
                val color = when (s.kind) {
                    TerminalContextParser.TokenKind.TABLE -> COLOR_TABLE_CHIP
                    TerminalContextParser.TokenKind.COLUMN -> COLOR_AMBER
                    TerminalContextParser.TokenKind.KEYWORD -> COLOR_SQL_CHIP
                    TerminalContextParser.TokenKind.FUNCTION -> COLOR_FUNC_CHIP
                    TerminalContextParser.TokenKind.COMMAND -> COLOR_CMD_CHIP
                    TerminalContextParser.TokenKind.ACTION -> COLOR_ACTION_CHIP
                }
                val label = if (s.kind == TerminalContextParser.TokenKind.TABLE) "▤ ${s.label}" else s.label
                chips.add(ChipSpec(label, s.insertText, color, immediate = s.immediate, replacePrefix = !s.immediate))
            }
        }

        // 2. Caso contrário, mostra chips inteligentes conforme a tela atual!
        if (chips.isEmpty()) {
            when (currentContext.mode) {
                TerminalContextParser.ScreenMode.MENU -> {
                    for ((num, label) in currentContext.menuOptions) {
                        chips.add(ChipSpec("[$num] $label", num, COLOR_PHOSPHOR, immediate = true))
                    }
                    chips.add(ChipSpec("guia", "guia", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("revisao", "revisao", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("Enter", "", COLOR_ACTION_CHIP, immediate = true))
                }
                TerminalContextParser.ScreenMode.MAP -> {
                    chips.add(ChipSpec("⚡ Próxima", "proxima", COLOR_PHOSPHOR, immediate = true))
                    chips.add(ChipSpec("▶ Entrar", "e", COLOR_PHOSPHOR, immediate = true))
                    chips.add(ChipSpec("◀", "a", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("▲", "w", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("▼", "s", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("▶", "d", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("1", "1", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("2", "2", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("3", "3", COLOR_AMBER, immediate = true))
                    if (currentContext.hasLobo) {
                        chips.add(ChipSpec("🐺 Lobo", "lobo", COLOR_DANGER_CHIP, immediate = true))
                    }
                    if (currentContext.hasChefe) {
                        chips.add(ChipSpec("⚔ Chefe", "chefe", COLOR_TABLE_CHIP, immediate = true))
                    }
                    if (currentContext.hasDevorador) {
                        chips.add(ChipSpec("★ Devorador", "devorador", COLOR_TABLE_CHIP, immediate = true))
                    }
                    chips.add(ChipSpec("Guia", "guia", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("Atlas", "atlas", COLOR_MUTED, immediate = true))
                    chips.add(ChipSpec("Menu", "menu", COLOR_MUTED, immediate = true))
                }
                TerminalContextParser.ScreenMode.DEVOURER -> {
                    chips.add(ChipSpec("⚡ /atacar", "/atacar", COLOR_PHOSPHOR, immediate = true))
                    chips.add(ChipSpec("/plano", "/plano", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("/indices", "/indices", COLOR_TABLE_CHIP, immediate = true))
                    chips.add(ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true))
                    for (tbl in currentContext.tables.take(3)) {
                        chips.add(ChipSpec("▤ $tbl", "$tbl ", COLOR_TABLE_CHIP))
                    }
                    for (col in currentContext.columns.take(6)) {
                        chips.add(ChipSpec(col, "$col ", COLOR_AMBER))
                    }
                    chips.add(ChipSpec("CREATE INDEX", "CREATE INDEX ", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("DROP INDEX", "DROP INDEX ", COLOR_DANGER_CHIP))
                    chips.add(ChipSpec("INCLUDE (", "INCLUDE (", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true))
                }
                TerminalContextParser.ScreenMode.CRONOS -> {
                    chips.add(ChipSpec("a:", "a: ", COLOR_PHOSPHOR))
                    chips.add(ChipSpec("b:", "b: ", COLOR_CMD_CHIP))
                    chips.add(ChipSpec("/locks", "/locks", COLOR_TABLE_CHIP, immediate = true))
                    chips.add(ChipSpec("/cancelar a", "/cancelar a", COLOR_DANGER_CHIP, immediate = true))
                    chips.add(ChipSpec("/cancelar b", "/cancelar b", COLOR_DANGER_CHIP, immediate = true))
                    chips.add(ChipSpec("/a", "/a", COLOR_PHOSPHOR, immediate = true))
                    chips.add(ChipSpec("/b", "/b", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("/receitas", "/receitas", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("BEGIN;", "BEGIN; ", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("COMMIT;", "COMMIT;", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("ROLLBACK;", "ROLLBACK;", COLOR_DANGER_CHIP))
                    chips.add(ChipSpec("/reset", "/reset", COLOR_DANGER_CHIP, immediate = true))
                    chips.add(ChipSpec("/voltar", "/voltar", COLOR_MUTED, immediate = true))
                }
                TerminalContextParser.ScreenMode.CREATIVE -> {
                    chips.add(ChipSpec("[1] Bancada", "1", COLOR_PHOSPHOR, immediate = true))
                    chips.add(ChipSpec("[2] Criar desafio", "2", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("[3] Jogar", "3", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("[4] Remover", "4", COLOR_DANGER_CHIP, immediate = true))
                    chips.add(ChipSpec("/limpar", "/limpar", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("[5] Voltar", "5", COLOR_MUTED, immediate = true))
                }
                else -> {
                    // Modo SQL ou genérico: tabelas/colunas da sala + comandos essenciais + cláusulas.
                    chips.add(ChipSpec("Ctrl-C", "", COLOR_DANGER_CHIP, isInterrupt = true))
                    chips.add(ChipSpec("Enter", "", COLOR_ACTION_CHIP, immediate = true))
                    chips.add(ChipSpec("/dados", "/dados", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("/esquema", "/esquema", COLOR_CMD_CHIP, immediate = true))
                    chips.add(ChipSpec("/dica", "/dica", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("/checar", "/checar", COLOR_PHOSPHOR, immediate = true))
                    chips.add(ChipSpec("/limpar", "/limpar", COLOR_AMBER, immediate = true))
                    chips.add(ChipSpec("/cena", "/cena", COLOR_TABLE_CHIP, immediate = true))
                    for (tbl in currentContext.tables.take(3)) {
                        chips.add(ChipSpec("▤ $tbl", "$tbl ", COLOR_TABLE_CHIP))
                    }
                    for (col in currentContext.columns.take(6)) {
                        chips.add(ChipSpec(col, "$col ", COLOR_AMBER))
                    }
                    chips.add(ChipSpec("SELECT", "SELECT ", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("FROM", "FROM ", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("WHERE", "WHERE ", COLOR_SQL_CHIP))
                    chips.add(ChipSpec("JOIN", "JOIN ", COLOR_SQL_CHIP))
                    chips.add(ChipSpec(";", ";", COLOR_AMBER))
                }
            }
        }

        contextChipRow.removeAllViews()
        for (spec in chips) {
            contextChipRow.addView(makeTouchChip(spec, heightDp = 32))
        }
    }

    private fun showCommandSheet() {
        val entries: List<Pair<String, String>> = when (currentContext.mode) {
            TerminalContextParser.ScreenMode.MENU -> listOf(
                "1" to "Continuar / Novo jogo",
                "guia" to "Abrir o Caderno SQL (25 fichas + 16 práticas)",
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
                add("guia" to "Caderno SQL")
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
                ACTION_EXPORT_SAVE -> "💾 Exportar save  —  $desc"
                ACTION_IMPORT_SAVE -> "📂 Importar save  —  $desc"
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
            setBackgroundColor(COLOR_BG)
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
        ioExecutor.execute {
            val result = runCatching {
                contentResolver.openOutputStream(uri, "wt")?.use { out ->
                    JourneyBackup.exportToZip(saveDir, out)
                } ?: throw IllegalStateException("Destino inacessível.")
            }
            uiHandler.post {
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
        ioExecutor.execute {
            var gameStopped = false
            val result = runCatching {
                val raw = contentResolver.openInputStream(uri)?.use { input ->
                    val buffer = ByteArrayOutputStream()
                    val chunk = ByteArray(8192)
                    var total = 0
                    while (true) {
                        val n = input.read(chunk)
                        if (n <= 0) break
                        total += n
                        if (total > JourneyBackup.MAX_IMPORT_ARCHIVE_BYTES) {
                            throw IllegalArgumentException("Arquivo excede o limite de 8 MiB.")
                        }
                        buffer.write(chunk, 0, n)
                    }
                    buffer.toByteArray()
                } ?: throw IllegalStateException("Arquivo inacessível.")

                // Interrompe o processo do jogo antes de substituir os arquivos de save/lock.
                sessionSeq.incrementAndGet()
                stopGameProcess()
                gameStopped = true
                val imported = JourneyBackup.importFromBytes(saveDir, raw)
                PtyBridge.nativeChmod(saveDir.absolutePath, 0b111_000_000)
                imported
            }
            uiHandler.post {
                if (result.isSuccess) {
                    val info = result.getOrThrow()
                    val msg = if (info.isFullArchive) {
                        "Backup completo importado (${info.fileCount} arquivo(s))! Reiniciando…"
                    } else {
                        "Save importado! Reiniciando a sessão…"
                    }
                    Toast.makeText(this, msg, Toast.LENGTH_LONG).show()
                    startSession()
                } else {
                    Toast.makeText(this, "Falha ao importar backup: ${result.exceptionOrNull()?.message}", Toast.LENGTH_LONG).show()
                    if (gameStopped) {
                        startSession()
                    }
                }
            }
        }
    }

    private fun toggleHorizontalScroll() {
        horizontalScrollMode = !horizontalScrollMode
        terminalView.setHorizontallyScrolling(horizontalScrollMode)
        hScrollView.isFillViewport = !horizontalScrollMode
        wrapButton.setTextColor(if (horizontalScrollMode) COLOR_BG else COLOR_MUTED)
        wrapButton.background = roundedDrawable(
            if (horizontalScrollMode) COLOR_CMD_CHIP else COLOR_CHIP_BG,
            if (horizontalScrollMode) COLOR_CMD_CHIP else COLOR_BORDER,
            dp(6),
        )
        terminalView.requestLayout()
        terminalView.post { updatePtySize() }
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

                val session = PtySession(fd = spawned[0], pid = spawned[1])
                if (sessionSeq.get() != currentSession) {
                    PtyBridge.nativeSignalGroup(session.pid, PtyBridge.SIGKILL)
                    PtyBridge.nativeWaitPid(session.pid)
                    session.closeFdOnce()
                    return@execute
                }
                synchronized(ptyLock) {
                    activeSession = session
                }

                uiHandler.post {
                    if (sessionSeq.get() == currentSession) {
                        setStatus(getString(R.string.status_ready), COLOR_PHOSPHOR)
                        terminalBuffer.clear()
                        scheduleRender()
                        updatePtySize()
                    }
                }

                startPtyReader(currentSession, session)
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
                // Este reader é o único proprietário do fechamento do master FD e do waitpid.
                exitCode = PtyBridge.nativeWaitPid(session.pid)
                session.closeFdOnce()
                synchronized(ptyLock) {
                    if (activeSession === session) {
                        activeSession = null
                    }
                }
            }

            if (!session.closing.get() && sessionSeq.get() == expectedSession) {
                appendSystemMessage("\n\n[Sessão encerrada (código $exitCode). Toque em ↻ para jogar novamente.]\n")
                uiHandler.post {
                    setStatus(getString(R.string.status_stopped), COLOR_MUTED)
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
        val normalized = JourneyBackup.normalizeTerminalSql(line)
        val session = synchronized(ptyLock) { activeSession } ?: return
        val bytes = (normalized + "\n").toByteArray(StandardCharsets.UTF_8)
        ioExecutor.execute {
            session.write(bytes)
        }
    }

    private fun sendCtrlC() {
        val session = synchronized(ptyLock) { activeSession } ?: return
        ioExecutor.execute {
            session.sendInterrupt()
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
        fontSizeSp = (fontSizeSp + deltaSp).coerceIn(8.5f, 19f)
        terminalView.setTextSize(TypedValue.COMPLEX_UNIT_SP, fontSizeSp)
        terminalView.post { updatePtySize() }
    }

    private fun estimateColumns(): Int {
        if (horizontalScrollMode) {
            return 96
        }
        val widthPx = scrollView.width.takeIf { it > 0 } ?: resources.displayMetrics.widthPixels
        val usablePx = (widthPx - dp(24)).coerceAtLeast(160)
        val charWidth = terminalView.paint.measureText("M").takeIf { it > 0f } ?: dp(7).toFloat()
        return (usablePx / charWidth).toInt().coerceIn(44, 110)
    }

    private fun updatePtySize() {
        val session = synchronized(ptyLock) { activeSession } ?: return
        val cols = estimateColumns()
        ioExecutor.execute {
            session.resize(cols, 32)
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
            val newCtx = TerminalContextParser.parse(terminalBuffer.recentPlainLines(80))
            val schemaChanged = newCtx.tables != currentContext.tables || newCtx.columns != currentContext.columns ||
                newCtx.mode != currentContext.mode
            currentContext = newCtx
            bannerView.mode = newCtx.mode
            refreshContextBar(force = false)
            if (builderVisible && schemaChanged) {
                rebuildBuilderTabs()
                rebuildBuilderGrid()
            }
            scrollView.post { scrollView.fullScroll(View.FOCUS_DOWN) }
        }, 30L)
    }

    private fun setStatus(text: String, dotColor: Int) {
        statusLabel.text = text
        statusDot.background = circleDrawable(dotColor)
    }

    private fun makeBarButton(label: String, textColor: Int, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(textColor)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
        isAllCaps = false
        minWidth = dp(34)
        minimumWidth = dp(34)
        minHeight = dp(30)
        minimumHeight = dp(30)
        setPadding(dp(7), 0, dp(7), 0)
        background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(6))
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            dp(30),
        ).apply {
            marginStart = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeSmallActionButton(label: String, textColor: Int, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(textColor)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 13.5f)
        isAllCaps = false
        minWidth = dp(32)
        minimumWidth = dp(32)
        minHeight = dp(40)
        minimumHeight = dp(40)
        setPadding(dp(4), 0, dp(4), 0)
        background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(7))
        layoutParams = LinearLayout.LayoutParams(dp(32), dp(40)).apply {
            marginEnd = dp(4)
        }
        setOnClickListener { onClick() }
    }

    private fun makeFooterButton(label: String, accent: Int, onClick: () -> Unit): Button = Button(this).apply {
        text = label
        setTextColor(accent)
        typeface = monoBold
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
        isAllCaps = false
        minHeight = dp(34)
        minimumHeight = dp(34)
        setPadding(dp(8), 0, dp(8), 0)
        background = roundedDrawable(COLOR_CHIP_BG, accent, dp(7))
        layoutParams = LinearLayout.LayoutParams(0, dp(34), 1f).apply {
            marginEnd = dp(5)
        }
        setOnClickListener { onClick() }
    }

    private fun makeTouchChip(spec: ChipSpec, heightDp: Int): Button = Button(this).apply {
        text = spec.label
        setTextColor(spec.accentColor)
        typeface = monoRegular
        setTextSize(TypedValue.COMPLEX_UNIT_SP, 11.5f)
        isAllCaps = false
        minWidth = dp(34)
        minimumWidth = dp(34)
        minHeight = dp(heightDp)
        minimumHeight = dp(heightDp)
        setPadding(dp(9), 0, dp(9), 0)
        background = roundedDrawable(COLOR_CHIP_BG, spec.accentColor, dp(7))
        layoutParams = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            dp(heightDp),
        ).apply {
            marginEnd = dp(6)
        }
        setOnClickListener {
            when {
                spec.isInterrupt -> sendCtrlC()
                spec.immediate -> sendLineToPty(spec.payload)
                else -> insertAtCursor(spec.payload, replaceActivePrefix = spec.replacePrefix)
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
        private const val REQ_EXPORT_SAVE = 4101
        private const val REQ_IMPORT_SAVE = 4102
        private const val PTY_READ_TIMEOUT = -2
        private const val ACTION_MULTILINE_EDITOR = "__action_multiline_editor__"
        private const val ACTION_EXPORT_SAVE = "__action_export_save__"
        private const val ACTION_IMPORT_SAVE = "__action_import_save__"

        private val COLOR_BG = Color.parseColor("#090D14")
        private val COLOR_BAR = Color.parseColor("#0F172A")
        private val COLOR_DRAWER_BG = Color.parseColor("#0D1422")
        private val COLOR_INPUT_BAR = Color.parseColor("#111B2E")
        private val COLOR_CHIP_BG = Color.parseColor("#162338")
        private val COLOR_BORDER = Color.parseColor("#253650")
        private val COLOR_TEXT = Color.parseColor("#D9E6F2")
        private val COLOR_TEXT_BRIGHT = Color.parseColor("#F8FAFC")
        private val COLOR_MUTED = Color.parseColor("#859AB3")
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
