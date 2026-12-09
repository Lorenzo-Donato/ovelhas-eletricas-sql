package io.github.lorenzodonato.ovelhaseletricas

import android.app.Activity
import android.app.AlertDialog
import android.content.Context
import android.content.Intent
import android.content.res.Configuration
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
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
import android.view.GestureDetector
import android.view.Gravity
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import android.view.ViewGroup
import android.view.ViewTreeObserver
import android.view.WindowInsets
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputMethodManager
import android.widget.Button
import android.widget.EditText
import android.widget.FrameLayout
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
    private lateinit var nowButton: Button
    private lateinit var sprites: SpriteBank

    // A tela acompanha o que acabou de acontecer. Se o jogador sobe para ler o histórico,
    // ela para de puxar e mostra o botão ▼ agora até ele voltar ao fim.
    private var followTail = true
    private var userScrollAt = 0L
    private lateinit var terminalView: RevealTextView
    private lateinit var reveal: SceneReveal
    private lateinit var revealButton: Button
    private lateinit var contextDeckContainer: LinearLayout
    private lateinit var bench: SqlBench
    private lateinit var chipRows: ChipRows
    private lateinit var builderToggleButton: Button
    private lateinit var inputField: EditText
    private lateinit var queryPanel: QueryPanel
    private lateinit var sendButton: Button

    private val ptyLock = Any()

    private var activeSession: PtySession? = null

    private var fontSizeSp: Float = 11.5f
    private var lastMeasuredCols: Int = 46
    private var bannerVisible: Boolean = true
    // Teclado do sistema aberto: a bancada recolhe e a cena perde o visor para não sumir.
    private var imeVisible: Boolean = false
    private var lastClears: Int = -1
    private val prefs by lazy { getSharedPreferences("ovelhas_ui", Context.MODE_PRIVATE) }
    private var settings = UiSettings()
    private lateinit var contextDeck: ContextDeck
    private var bannerEncounter = false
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

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        loadBundledFonts()
        sprites = SpriteBank(this)
        settings = UiSettings.fromPrefs { prefs.getString(it, null) }
        Touch.size = settings.touch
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
                    onImeVisibility(insets.isVisible(WindowInsets.Type.ime()))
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
        topBar.addView(makeBarButton("☰", COLOR_TEXT_BRIGHT) { commandSheet.showCommands(currentContext.mode) })
        revealButton = makeBarButton(RevealSpeed.NORMAL.icon, COLOR_PHOSPHOR) { cycleRevealSpeed() }
        topBar.addView(revealButton)
        topBar.addView(makeBarButton("⚙", COLOR_AMBER) { openSettings() })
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
        bannerView = ElectricSheepBannerView(this, sprites).apply {
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp(58),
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
        terminalView = RevealTextView(this).apply {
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
            val tap = GestureDetector(this@MainActivity, object : GestureDetector.SimpleOnGestureListener() {
                override fun onSingleTapUp(e: MotionEvent): Boolean = reveal.onTap()
            })
            setOnTouchListener { _, event ->
                tap.onTouchEvent(event)
                false
            }
        }

        scrollView = StickyScrollView(this).apply {
            isFillViewport = true
            isVerticalScrollBarEnabled = true
            setBackgroundColor(COLOR_LCD_BG)
            // O ScrollView fica com o foco: o TextView selecionável não puxa a tela para o topo.
            isFocusableInTouchMode = true
            descendantFocusability = ViewGroup.FOCUS_BEFORE_DESCENDANTS
            layoutParams = FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT,
            )
            addView(terminalView)
            val swipe = GestureDetector(this@MainActivity, object : GestureDetector.SimpleOnGestureListener() {
                override fun onFling(e1: MotionEvent?, e2: MotionEvent, velocityX: Float, velocityY: Float): Boolean {
                    val start = e1 ?: return false
                    val dx = e2.x - start.x
                    val dy = e2.y - start.y
                    if (!currentContext.pager || kotlin.math.abs(dx) < dp(56) || kotlin.math.abs(dx) < kotlin.math.abs(dy) * 1.5f) {
                        return false
                    }
                    sendLineToPty(if (dx < 0) ">" else "<")
                    return true
                }
            })
            setOnTouchListener { _, event ->
                userScrollAt = android.os.SystemClock.uptimeMillis()
                swipe.onTouchEvent(event) && currentContext.pager
            }
            setOnScrollChangeListener { _, _, _, _, _ ->
                // Durante a revelação quem rola é ela; só o dedo do jogador a interrompe.
                if (reveal.active) {
                    if (android.os.SystemClock.uptimeMillis() - userScrollAt > 400) return@setOnScrollChangeListener
                    reveal.finish(toEnd = false)
                }
                val near = TerminalFollow.isNearBottom(scrollY, height, terminalView.height, dp(24))
                followTail = TerminalFollow.keepsFollowing(near, followTail, android.os.SystemClock.uptimeMillis() - userScrollAt)
                nowButton.visibility = if (followTail) View.GONE else View.VISIBLE
            }
        }
        nowButton = Button(this).apply {
            text = "▼ agora"
            setTextColor(COLOR_LCD_BG)
            typeface = monoBold
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 12f)
            isAllCaps = false
            minHeight = dp(30)
            minimumHeight = dp(30)
            setPadding(dp(12), 0, dp(12), 0)
            background = roundedDrawable(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(15))
            visibility = View.GONE
            layoutParams = FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                dp(30),
                Gravity.BOTTOM or Gravity.END,
            ).apply { setMargins(0, 0, dp(10), dp(10)) }
            setOnClickListener { jumpToNow() }
        }
        val continueButton = Button(this).apply {
            text = "▼"
            setTextColor(COLOR_PHOSPHOR)
            typeface = monoBold
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 15f)
            minHeight = 0
            minimumHeight = 0
            setPadding(dp(14), 0, dp(14), 0)
            background = roundedRect(COLOR_LCD_BG, COLOR_PHOSPHOR, dp(15))
            visibility = View.GONE
            layoutParams = FrameLayout.LayoutParams(dp(56), dp(32), Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL)
                .apply { bottomMargin = dp(8) }
            setOnClickListener { reveal.onTap() }
            startAnimation(android.view.animation.AlphaAnimation(1f, 0.25f).apply {
                duration = 520
                repeatMode = android.view.animation.Animation.REVERSE
                repeatCount = android.view.animation.Animation.INFINITE
            })
        }
        reveal = SceneReveal(terminalView, scrollView, continueButton).apply {
            speed = RevealSpeed.of(prefs.getString("reveal", null))
        }
        revealButton.text = reveal.speed.icon
        val screenFrame = FrameLayout(this).apply {
            layoutParams = LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1f,
            )
            addView(scrollView)
            addView(nowButton)
            addView(continueButton)
        }
        terminalBezel.addView(screenFrame)
        // Painel da consulta: a SQL em montagem, formatada e colorida, logo abaixo da cena.
        queryPanel = QueryPanel(this, monoRegular to monoBold, ::dp)
        terminalBezel.addView(queryPanel.view)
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

        // Área adaptativa do deck inferior (Menu / D-Pad do Mapa / Próximo passo do SQL)
        contextDeckContainer = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(COLOR_DECK_BG)
            setPadding(dp(6), dp(5), dp(6), dp(4))
        }
        chipRows = ChipRows(this, monoRegular, ::dp)
        bench = SqlBench(this, monoBold, ::dp, benchHost)
        contextDeck = ContextDeck(this, ContextDeck.Fonts(monoRegular, monoBold), sprites, ::dp, deckHost)

        // 5. Barra de entrada portátil: [SQL] [↑] [↓] [EditText] [↵]
        val inputBar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER_VERTICAL
            setBackgroundColor(COLOR_INPUT_BAR)
            setPadding(dp(6), dp(5), dp(6), dp(6))
        }

        builderToggleButton = makeSmallActionButton("SQL", COLOR_PHOSPHOR) { toggleBench() }.apply {
            layoutParams = LinearLayout.LayoutParams(dp(Touch.h(42)), dp(Touch.h(40))).apply {
                marginEnd = dp(4)
            }
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 11f)
        }
        inputBar.addView(builderToggleButton)
        inputBar.addView(makeSmallActionButton("↑", COLOR_TEXT) { navigateHistory(-1) })
        inputBar.addView(makeSmallActionButton("↓", COLOR_TEXT) { navigateHistory(+1) })

        inputField = CursorEditText(this).apply {
            onCursor = { updateQueryPanel() }
            hint = getString(R.string.input_hint)
            setHintTextColor(COLOR_MUTED)
            setTextColor(COLOR_TEXT_BRIGHT)
            typeface = monoRegular
            setTextSize(TypedValue.COMPLEX_UNIT_SP, 13f)
            inputType = InputType.TYPE_CLASS_TEXT or
                InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS or
                InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
            imeOptions = EditorInfo.IME_ACTION_SEND or EditorInfo.IME_FLAG_NO_EXTRACT_UI
            // A bancada tátil é o teclado padrão; o do sistema só abre pelo botão ⌨ ABC.
            showSoftInputOnFocus = false
            maxLines = 5
            isVerticalScrollBarEnabled = true
            minHeight = dp(Touch.h(40))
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
            minWidth = dp(Touch.h(46))
            minimumWidth = dp(Touch.h(46))
            minHeight = dp(Touch.h(40))
            minimumHeight = dp(Touch.h(40))
            setPadding(dp(10), 0, dp(10), 0)
            background = roundedDrawable(COLOR_PHOSPHOR, COLOR_PHOSPHOR, dp(10))
            setOnClickListener { submitCurrentInput() }
        }
        inputBar.addView(sendButton)

        controlsPane.addView(inputBar)
        controlsPane.addView(makeDivider(COLOR_BORDER))
        controlsPane.addView(contextDeckContainer)
        controlsPane.addView(bench.view)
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
            if (isSqlMode && !bench.visible) toggleBench(true)
        } else {
            terminalPane.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f)
            splitDivider.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(1).coerceAtLeast(1))
            controlsPane.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
        }
        applyBannerHeight()
        if (bench.visible) bench.rebuild()
        contentHost.requestLayout()
    }

    // Em luta (chefe, lobo, Devorador...) o visor cresce para o retrato do adversário ficar à vista.
    private fun applyBannerHeight() {
        val landscape = isLandscape()
        val height = when {
            bannerEncounter && landscape -> 54
            bannerEncounter -> 88
            landscape -> 34
            else -> 58
        }
        bannerView.layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, dp(height))
    }

    private fun openSettings() {
        SettingsDialog(this, monoBold, ::dp).show(settings, currentContext.isEnglish) { chosen ->
            settings = chosen
            Touch.size = chosen.touch
            prefs.edit().apply { chosen.toPrefs().forEach { (k, v) -> putString(k, v) } }.apply()
            // Os botões são refeitos com as alturas novas.
            rebuildTouchChrome()
        }
    }

    private fun rebuildTouchChrome() {
        setContentViewKeepingSession()
    }

    private fun setContentViewKeepingSession() {
        val typed = inputField.text?.toString().orEmpty()
        val benchWasVisible = bench.visible
        setContentView(buildUi())
        inputField.setText(typed)
        inputField.setSelection(typed.length)
        if (benchWasVisible) toggleBench(true)
        scheduleRender()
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

    private fun toggleBench(show: Boolean = !bench.visible) {
        bench.toggle(show)
        builderToggleButton.background = roundedDrawable(if (show) COLOR_PHOSPHOR else COLOR_CHIP_BG, COLOR_PHOSPHOR, dp(8))
        builderToggleButton.setTextColor(if (show) COLOR_LCD_BG else COLOR_PHOSPHOR)
        if (show) {
            inputField.showSoftInputOnFocus = false
            hideSystemKeyboard()
        }
    }

    private val isSqlMode: Boolean
        get() = currentContext.mode == TerminalContextParser.ScreenMode.SQL ||
            currentContext.mode == TerminalContextParser.ScreenMode.DEVOURER ||
            currentContext.mode == TerminalContextParser.ScreenMode.CRONOS

    // Ao entrar numa bancada SQL a tela de baixo já abre com as peças; fora dela, recolhe.
    private fun syncBenchWithMode(previous: TerminalContextParser.ScreenMode) {
        if (previous == currentContext.mode || imeVisible) return
        if (isSqlMode != bench.visible) toggleBench(isSqlMode)
    }

    private val benchHost = object : SqlBench.Host {
        override val context get() = currentContext
        override fun onChip(spec: ChipSpec) = handleChip(spec)
        override fun onNumKey(key: String) = typeNumKey(key)
        override fun onFooter(action: SqlBench.Footer) = when (action) {
            SqlBench.Footer.WORD_BACK -> editInput { it.deleteWord() }
            SqlBench.Footer.EDITOR -> commandSheet.showEditor()
            SqlBench.Footer.CLEAR -> inputField.setText("")
            SqlBench.Footer.BACKSPACE -> editInput { it.backspace() }
            SqlBench.Footer.KEYBOARD -> showSystemKeyboard()
            SqlBench.Footer.SEND -> submitCurrentInput()
        }
        override fun widthPx() = controlsPane.width.takeIf { it > 0 }
            ?: if (isLandscape()) (resources.displayMetrics.widthPixels * 0.42f).toInt() else resources.displayMetrics.widthPixels
        override fun landscape() = isLandscape()
        override fun maxGridPx() = (resources.displayMetrics.heightPixels * 0.24f).toInt()
    }

    private val deckHost = object : ContextDeck.Host {
        override fun send(line: String) = sendLineToPty(line)
        override fun onChip(spec: ChipSpec) = handleChip(spec)
        override fun showKeyboard() = showSystemKeyboard()
        override fun widthPx() = benchHost.widthPx()
        override fun landscape() = isLandscape()
    }

    private fun handleChip(spec: ChipSpec) {
        when {
            spec.isInterrupt -> sendCtrlC()
            spec.immediate -> sendLineToPty(spec.payload)
            else -> editInput { it.insert(spec.payload, replacePrefix = spec.replacePrefix, autoPair = settings.autoPair, raw = spec.raw) }
        }
    }

    private fun typeNumKey(key: String) = editInput { it.numKey(key, settings.autoPair) }

    // Toda edição da linha passa pelo InputModel (puro, testado na JVM) e volta ao EditText.
    private fun editInput(change: (InputModel) -> InputModel) {
        val current = inputField.text?.toString().orEmpty()
        val model = InputModel(current, inputField.selectionStart.coerceIn(0, current.length))
        val next = change(model)
        if (next.text != current) inputField.setText(next.text)
        inputField.setSelection(next.cursor.coerceIn(0, next.text.length))
        inputField.requestFocus()
    }

    // Teclado do sistema só para texto livre (literais, nomes novos). Ao fechar, volta a bancada.
    private fun showSystemKeyboard() {
        inputField.showSoftInputOnFocus = true
        inputField.requestFocus()
        val imm = getSystemService(Context.INPUT_METHOD_SERVICE) as? InputMethodManager
        imm?.showSoftInput(inputField, InputMethodManager.SHOW_IMPLICIT)
    }

    private fun hideSystemKeyboard() {
        val imm = getSystemService(Context.INPUT_METHOD_SERVICE) as? InputMethodManager
        imm?.hideSoftInputFromWindow(inputField.windowToken, 0)
    }

    private fun onImeVisibility(visible: Boolean) {
        if (visible == imeVisible) return
        imeVisible = visible
        bannerView.visibility = if (visible || !bannerVisible) View.GONE else View.VISIBLE
        if (visible) {
            bench.view.visibility = View.GONE
        } else {
            inputField.showSoftInputOnFocus = false
            bench.view.visibility = if (bench.visible) View.VISIBLE else View.GONE
        }
    }

    private fun cycleRevealSpeed() {
        reveal.finish()
        reveal.speed = reveal.speed.next()
        prefs.edit().putString("reveal", reveal.speed.name).apply()
        revealButton.text = reveal.speed.icon
        val label = when (reveal.speed) {
            RevealSpeed.NORMAL -> "Texto aos poucos, com ▼ a cada tela (toque na cena para seguir)"
            RevealSpeed.FAST -> "Texto rápido, sem paradas"
            RevealSpeed.INSTANT -> "Texto instantâneo (salta para o fim)"
        }
        Toast.makeText(this, label, Toast.LENGTH_SHORT).show()
    }

    /**
     * Atualiza o Deck Inferior estilo Nintendo DS / 3DS / PSP:
     * - 100% visível sem scroll horizontal;
     * - Menu em grade tátil de 2 colunas;
     * - Mapa com D-Pad cruzado real + botões de ação A/B e seletor de grau 1/2/3;
     * - SQL / Cronos / Devorador com autocomplete ao vivo ou grade compacta de atalhos + tabelas.
     */
    private fun updateQueryPanel() {
        if (!::queryPanel.isInitialized) return
        queryPanel.update(settings.queryPanel && isSqlMode, currentContext.fragmentPrefix, inputField.text?.toString().orEmpty(), inputField.selectionStart, currentContext)
    }

    private fun refreshContextDeck(force: Boolean = false) {
        updateQueryPanel()
        val input = inputField.text?.toString().orEmpty()
        val cursor = inputField.selectionStart.coerceIn(0, input.length)
        val before = input.substring(0, cursor)
        val (_, prefix) = TerminalContextParser.activePrefix(input, cursor)

        val key = "${currentContext.mode}|${if (isSqlMode) before else prefix}|${currentContext.menuOptions.joinToString(",")}|" +
            "${currentContext.tables.joinToString(",")}|${currentContext.columns.joinToString(",")}|" +
            "${currentContext.hasDevorador}|${currentContext.hasChefe}|${currentContext.hasLobo}|${isLandscape()}|" +
            "${currentContext.map}|${currentContext.pager}"
        if (!force && key == lastContextKey) return
        lastContextKey = key

        updateHingeLabel(prefix, before)
        contextDeckContainer.removeAllViews()

        // 1. Cena em páginas: barra de virar página, como num livro de bolso.
        if (currentContext.pager && prefix.isEmpty()) {
            val c = currentContext
            contextDeckContainer.addView(PagerDeck.build(this, PagerDeck.Style(monoBold, ::dp), c.pagerPage, c.pagerTotal, c.isEnglish) { sendLineToPty(it) })
            return
        }

        // 2. Bancada SQL: autocompletar da palavra em curso ou as peças do próximo passo.
        if (isSqlMode && fillSqlSteps(before, prefix)) return

        // 3. Deck tátil dedicado por tela: menu, mapa, escolhas, Pasto Livre, Devorador, Cronos.
        contextDeck.build(contextDeckContainer, currentContext)
    }

    private fun fillSqlSteps(typedBefore: String, prefix: String): Boolean {
        val assist = settings.assist
        // No /preencher o campo continua uma consulta: o assistente lê o começo dela também.
        val before = currentContext.fragmentPrefix + typedBefore
        val inLiteral = SqlAssist.openLiteral(before) != null
        val chips = when {
            assist == AssistLevel.OFF -> ChipCatalog.sqlCompact(currentContext).filter { it.immediate || it.isInterrupt }
            prefix.isNotEmpty() && !inLiteral -> ChipCatalog.completions(currentContext, before, prefix)
            !assist.nextSteps -> ChipCatalog.sqlCompact(currentContext).filter { it.immediate || it.isInterrupt }
            before.isBlank() && currentContext.mode != TerminalContextParser.ScreenMode.SQL -> return false
            else -> {
                val advice = SqlAssist.advise(before, currentContext)
                if (advice.wantsNumber && settings.autoNumPad) bench.showNumPad()
                ChipCatalog.nextSteps(advice, typedBefore.isBlank() && currentContext.fragmentPrefix.isEmpty(), currentContext)
            }
        }
        if (chips.isEmpty()) return false
        chipRows.populate(contextDeckContainer, chips, benchHost.widthPx(), 31, maxRows = 2, onChip = ::handleChip)
        return true
    }

    private fun updateHingeLabel(prefix: String, before: String) {
        val pt = !currentContext.isEnglish
        val (label, color) = when {
            prefix.isNotEmpty() -> (if (pt) "● AUTOCOMPLETE · TOQUE PARA INSERIR" else "● AUTOCOMPLETE · TAP TO INSERT") to COLOR_PHOSPHOR
            isSqlMode && before.isNotBlank() -> (if (pt) "● PRÓXIMO PASSO · VOCÊ ESCOLHE A PEÇA" else "● NEXT STEP · YOU PICK THE PIECE") to COLOR_PHOSPHOR
            currentContext.choices.isNotEmpty() -> (if (pt) "● ESCOLHA · TOQUE NUMA OPÇÃO" else "● CHOOSE · TAP AN OPTION") to COLOR_AMBER
            else -> modeHingeLabel()
        }
        hingeModeLabel.text = label
        hingeModeLabel.setTextColor(color)
    }

    private fun modeHingeLabel(): Pair<String, Int> {
        val pt = !currentContext.isEnglish
        return when {
            currentContext.mode == TerminalContextParser.ScreenMode.MENU ->
                (if (pt) "● ESTAÇÃO · TOQUE PARA ESCOLHER" else "● STATION · TOUCH DECK") to COLOR_PHOSPHOR
            currentContext.mode == TerminalContextParser.ScreenMode.CHOICE ->
                (if (pt) "● CAMPO · ⌨ PARA ESCREVER" else "● FIELD · ⌨ TO TYPE") to COLOR_AMBER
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
    }

    @Deprecated("Deprecated in Java")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        saveTransfer.onActivityResult(requestCode, resultCode, data)
    }

    private val commandSheet: CommandSheet by lazy {
        CommandSheet(this, monoRegular, object : CommandSheet.Host {
            override fun send(line: String) = sendLineToPty(line)
            override fun currentInput() = inputField.text?.toString().orEmpty()
            override fun setInput(text: String) {
                inputField.setText(text)
                inputField.setSelection(text.length)
            }
            override fun remember(sql: String) {
                commandHistory.add(sql)
                if (commandHistory.size > 160) commandHistory.removeAt(0)
                historyIndex = commandHistory.size
            }
            override fun exportSave() = saveTransfer.launchExport()
            override fun importSave() = saveTransfer.launchImport()
        })
    }

    private val saveTransfer: SaveTransfer by lazy {
        SaveTransfer(this, object : SaveTransfer.Host {
            override val saveDir: File get() = File(runtime.workDirPath)
            override val isDestroyed: Boolean get() = destroyed.get()
            override fun runIo(task: () -> Unit) = ptyWriteExecutor.execute(task)
            override fun runLifecycle(task: () -> Unit) = lifecycleExecutor.execute(task)
            override fun postUi(task: () -> Unit) {
                uiHandler.post(task)
            }
            override fun engineValidator() = runtime.createEngineValidator { destroyed.get() }
            override fun stopGameForSwap() {
                sessionSeq.incrementAndGet()
                stopGameProcess()
            }
            override fun restartGame() = startSession()
        })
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

                val session = PtySession(fd = spawned[0], pid = spawned[1], lock = ptyLock)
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
        val typed = JourneyBackup.normalizeTerminalSql(inputField.text?.toString() ?: "")
        // Na bancada, aspas e parênteses esquecidos abertos são fechados antes de enviar.
        val text = if (isSqlMode && settings.autoPair && !typed.trimStart().startsWith("/")) InputModel.balanced(typed) else typed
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
        reveal.finish()
        jumpToNow()
        sendLineToPty(text)
    }

    private fun sendLineToPty(line: String) {
        if (destroyed.get()) return
        if (reveal.active) reveal.finish()
        if (!followTail) uiHandler.post { jumpToNow() }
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
            val previousScroll = scrollView.scrollY
            val cols = estimateColumns()
            lastMeasuredCols = cols
            val oldText = terminalView.text
            val clears = terminalBuffer.clears
            val rendered = terminalBuffer.render(maxCols = cols)
            terminalView.text = rendered
            val sceneCleared = lastClears != -1 && clears != lastClears
            lastClears = clears
            val newCtx = TerminalContextParser.parse(terminalBuffer.recentPlainLines(80), terminalBuffer.engine)
            val schemaChanged = newCtx.tables != currentContext.tables || newCtx.columns != currentContext.columns ||
                newCtx.mode != currentContext.mode
            val previousMode = currentContext.mode
            currentContext = newCtx
            bannerView.mode = newCtx.mode
            bannerView.mood = newCtx.mood
            bannerView.roomBadge = newCtx.roomBadge
            bannerView.progressBadge = newCtx.progressBadge
            bannerView.portrait = newCtx.portrait
            if (newCtx.encounter != bannerEncounter) {
                bannerEncounter = newCtx.encounter
                applyBannerHeight()
            }
            refreshContextDeck(force = false)
            syncBenchWithMode(previousMode)
            if (bench.visible && schemaChanged) bench.rebuild()
            keepScrollAfterLayout(previousScroll, oldText, rendered, sceneCleared)
        }, 28L)
    }

    // Depois do novo texto, a próxima passada de desenho decide a posição: no fim, se a tela
    // acompanhava o presente; onde o jogador estava, se ele lia o histórico.
    // Texto novo grande com a tela no presente: a revelação assume (aos poucos, do começo dele).
    private fun keepScrollAfterLayout(previousScroll: Int, old: CharSequence, new: CharSequence, sceneCleared: Boolean) {
        val observer = scrollView.viewTreeObserver
        observer.addOnPreDrawListener(object : ViewTreeObserver.OnPreDrawListener {
            override fun onPreDraw(): Boolean {
                scrollView.viewTreeObserver.removeOnPreDrawListener(this)
                if (followTail && reveal.onContentChanged(old, new, sceneCleared)) return true
                val bottom = (terminalView.height - scrollView.height).coerceAtLeast(0)
                scrollView.scrollTo(0, if (followTail) bottom else previousScroll.coerceAtMost(bottom))
                return true
            }
        })
    }

    private fun jumpToNow() {
        followTail = true
        nowButton.visibility = View.GONE
        scrollView.scrollTo(0, (terminalView.height - scrollView.height).coerceAtLeast(0))
    }

    private fun setStatus(text: String, dotColor: Int) {
        statusLabel.text = text
        statusDot.background = circleDrawable(dotColor)
    }

    private fun makeBarButton(label: String, textColor: Int, onClick: () -> Unit): Button =
        chromeButton(label, textColor, bar = true, onClick).apply {
            layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, dp(Touch.h(29))).apply { marginStart = dp(4) }
        }

    private fun makeSmallActionButton(label: String, textColor: Int, onClick: () -> Unit): Button =
        chromeButton(label, textColor, bar = false, onClick).apply {
            layoutParams = LinearLayout.LayoutParams(dp(Touch.h(32)), dp(Touch.h(40))).apply { marginEnd = dp(4) }
        }

    private fun chromeButton(label: String, color: Int, bar: Boolean, onClick: () -> Unit) =
        Button(this).apply {
            val sp = if (bar) 11.5f else 13f
            val heightDp = Touch.h(if (bar) 29 else 40)
            val padDp = if (bar) 6 else 4
            val radiusDp = if (bar) 7 else 8
            text = label
            setTextColor(color)
            typeface = monoBold
            setTextSize(TypedValue.COMPLEX_UNIT_SP, sp)
            isAllCaps = false
            minWidth = dp(Touch.h(32)).also { minimumWidth = it }
            minHeight = dp(heightDp).also { minimumHeight = it }
            setPadding(dp(padDp), 0, dp(padDp), 0)
            background = roundedDrawable(COLOR_CHIP_BG, COLOR_BORDER, dp(radiusDp))
            setOnClickListener { onClick() }
        }

    private fun makeDivider(color: Int = COLOR_BORDER): View = View(this).apply {
        setBackgroundColor(color)
        layoutParams = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 1)
    }

    private fun roundedDrawable(fill: Int, stroke: Int, radiusPx: Int, strokePx: Int = 1): GradientDrawable =
        roundedRect(fill, stroke, radiusPx, strokePx)

    private fun circleDrawable(color: Int): GradientDrawable = GradientDrawable().apply {
        shape = GradientDrawable.OVAL
        setColor(color)
    }

    private fun dp(value: Int): Int =
        TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value.toFloat(), resources.displayMetrics).toInt()

    companion object {
        private const val PTY_READ_TIMEOUT = -2
    }
}
