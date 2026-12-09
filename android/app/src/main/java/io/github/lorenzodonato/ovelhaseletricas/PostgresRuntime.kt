package io.github.lorenzodonato.ovelhaseletricas

import android.content.Context
import android.os.Build
import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.BufferedReader
import java.io.File
import java.io.FileOutputStream
import java.io.InputStreamReader
import java.nio.charset.StandardCharsets
import java.util.ArrayDeque
import java.util.concurrent.TimeUnit
import java.util.zip.ZipInputStream

class PostgresRuntime(private val context: Context) {
    private val nativeLibDir = File(context.applicationInfo.nativeLibraryDir)
    private val shareDir = File(context.filesDir, "pgshare")
    private val saveDir = File(context.filesDir, "save")
    // O cluster é recriado a cada partida, mas não pode ficar em cacheDir: o Android apaga o cache
    // quando quer, inclusive enquanto o initdb roda. noBackupFilesDir é privado, não é limpo pelo
    // sistema e fica fora do backup, como o allowBackup="false" já pede.
    private val sockDir = File(context.noBackupFilesDir, "pgsock")
    private val tmpDir = File(context.noBackupFilesDir, "tmp")
    private val dataDir = File(context.noBackupFilesDir, "pgdata")

    @Volatile
    private var pgProcess: Process? = null

    // Geração do cluster que esta instância subiu. Só quem é o dono atual pode desligá-lo.
    private var geracao = 0L

    private val recentLogs = ArrayDeque<String>(80)

    val savePath: String
        get() = File(saveDir, ".ovelhas-save").absolutePath

    val socketPath: String
        get() = sockDir.absolutePath

    val gameExecutablePath: String
        get() = File(nativeLibDir, "libovelhas.so").absolutePath

    val workDirPath: String
        get() = saveDir.absolutePath

    fun gameEnvironment(): Map<String, String> = linkedMapOf(
        "OVE_DB" to "host=${sockDir.absolutePath} dbname=sonhos_sql user=pastor",
        "OVE_SAVE" to savePath,
        "LD_LIBRARY_PATH" to nativeLibDir.absolutePath,
        "TMPDIR" to tmpDir.absolutePath,
        "HOME" to context.filesDir.absolutePath,
        "TERM" to "xterm-256color",
        "LANG" to "C.UTF-8",
        "LC_ALL" to "C.UTF-8",
        // Eventos estruturados (OSC 7770): tipo de entrada, cena e retrato do chefe.
        "OVE_EVENTOS" to "1",
    )

    private fun pgEnvironment(): Map<String, String> = linkedMapOf(
        "LD_LIBRARY_PATH" to nativeLibDir.absolutePath,
        "OVE_PG_SHARE" to shareDir.absolutePath,
        "OVE_PG_LIB" to nativeLibDir.absolutePath,
        "TMPDIR" to tmpDir.absolutePath,
        "HOME" to context.filesDir.absolutePath,
        "LANG" to "C.UTF-8",
        "LC_ALL" to "C.UTF-8",
    )

    fun createEngineValidator(isCancelled: () -> Boolean = { false }): JourneyBackup.ContentValidator =
        object : JourneyBackup.ContentValidator {
            override fun validateSave(file: File): String? = runEngineValidation("--validar-save", file, isCancelled)
            override fun validateChallenge(file: File): String? = runEngineValidation("--validar-desafio", file, isCancelled)
        }

    private fun runEngineValidation(flag: String, file: File, isCancelled: () -> Boolean): String? {
        val exe = File(nativeLibDir, "libovelhas.so")
        if (!exe.exists() || !exe.canExecute()) {
            return "Validador nativo indisponível."
        }
        ensurePrivateDir(tmpDir)
        return try {
            val res = SubprocessRunner.runWithTimeout(
                cmd = listOf(exe.absolutePath, flag, file.absolutePath),
                env = linkedMapOf(
                    "LD_LIBRARY_PATH" to nativeLibDir.absolutePath,
                    "TMPDIR" to tmpDir.absolutePath,
                    "HOME" to context.filesDir.absolutePath,
                    "LANG" to "C.UTF-8",
                    "LC_ALL" to "C.UTF-8",
                ),
                cwd = tmpDir,
                timeoutMs = 10_000L,
                isCancelled = isCancelled,
            )
            if (res.exitCode == 0) null else res.output.ifBlank { "Arquivo rejeitado pelo motor (código ${res.exitCode})." }
        } catch (t: Throwable) {
            t.message ?: t.javaClass.simpleName
        }
    }

    private fun preparePrivateDirs() {
        ensurePrivateDir(saveDir)
        // Versões anteriores montavam o cluster em cacheDir; o que sobrou lá não serve mais.
        for (legado in listOf("pgsock", "tmp", "pgdata")) {
            File(context.cacheDir, legado).deleteRecursively()
        }
        recreatePrivateDir(sockDir)
        recreatePrivateDir(tmpDir)
        recreatePrivateDir(dataDir)
    }

    fun start(
        onProgress: (String) -> Unit,
        isCancelled: () -> Boolean = { false },
    ): Unit = synchronized(LOCK) {
        stop()
        // A partir daqui o cluster é desta instância: um stop() atrasado de uma Activity
        // anterior não pode mais apagar estas pastas nem derrubar este servidor.
        geracao = ++ultimaGeracao
        dono = geracao

        try {
            checkNotCancelled(isCancelled)
            onProgress("Preparando diretórios privados (0700)…")
            if (JourneyBackup.recoverInterruptedImport(saveDir)) {
                onProgress("Importação interrompida desfeita: a jornada anterior voltou ao lugar.")
            }
            preparePrivateDirs()

            checkRequiredBinaries()

            checkNotCancelled(isCancelled)
            ensurePgShareExtracted(onProgress)

            checkNotCancelled(isCancelled)
            onProgress("Inicializando cluster PostgreSQL 17 (offline)…")
            val initResult = SubprocessRunner.runWithTimeout(
                cmd = listOf(
                    File(nativeLibDir, "libinitdb.so").absolutePath,
                    "-D", dataDir.absolutePath,
                    "-U", "postgres",
                    "--no-locale",
                    "--encoding=UTF8",
                    "--auth=trust",
                    "-L", shareDir.absolutePath,
                ),
                env = pgEnvironment(),
                cwd = dataDir,
                timeoutMs = 45_000L,
                isCancelled = isCancelled,
            )
            if (initResult.exitCode != 0) {
                throw IllegalStateException("Falha no initdb (código ${initResult.exitCode}):\n${initResult.output}")
            }

            writeOfflineConf()

            checkNotCancelled(isCancelled)
            onProgress("Subindo servidor PostgreSQL 17 em socket Unix privado…")
            synchronized(recentLogs) { recentLogs.clear() }
            val pb = ProcessBuilder(
                File(nativeLibDir, "libpostgres.so").absolutePath,
                "-D", dataDir.absolutePath,
            )
            pb.directory(dataDir)
            pb.redirectErrorStream(true)
            pb.environment().putAll(pgEnvironment())
            val proc = pb.start()
            pgProcess = proc

            startLogReader(proc)

            waitUntilSocketReady(proc, isCancelled)
            waitUntilAcceptingConnections(proc, isCancelled)

            checkNotCancelled(isCancelled)
            onProgress("Aplicando bootstrap.sql e isolamento de papéis (db/guard.sql)…")
            val bootstrapFile = File(shareDir, "bootstrap.sql")
            val bootResult = SubprocessRunner.runWithTimeout(
                cmd = listOf(
                    File(nativeLibDir, "libpsql.so").absolutePath,
                    "-X",
                    "-v", "ON_ERROR_STOP=1",
                    "-h", sockDir.absolutePath,
                    "-U", "postgres",
                    "-d", "postgres",
                    "-f", bootstrapFile.absolutePath,
                ),
                env = pgEnvironment(),
                cwd = shareDir,
                timeoutMs = 30_000L,
                isCancelled = isCancelled,
            )
            if (bootResult.exitCode != 0) {
                throw IllegalStateException(
                    "Falha ao preparar o banco sonhos_sql:\n${bootResult.output}\n${tailLogs()}",
                )
            }
        } catch (t: Throwable) {
            runCatching { stop() }
            throw t
        }
    }

    private fun checkRequiredBinaries() {
        val requiredBins = listOf("libinitdb.so", "libpostgres.so", "libpsql.so", "libovelhas.so")
        for (bin in requiredBins) {
            val f = File(nativeLibDir, bin)
            if (!f.exists() || !f.canExecute()) {
                throw IllegalStateException("Binário nativo ausente ou sem permissão de execução: ${f.absolutePath}")
            }
        }
    }

    private fun writeOfflineConf() {
        val confFile = File(dataDir, "postgresql.conf")
        val sockEscaped = sockDir.absolutePath.replace("'", "''")
        val libEscaped = nativeLibDir.absolutePath.replace("'", "''")
        confFile.appendText(
            buildString {
                appendLine()
                appendLine("# Configuração offline e segura do APK Ovelhas Elétricas")
                appendLine("listen_addresses = ''")
                appendLine("unix_socket_directories = '$sockEscaped'")
                appendLine("unix_socket_permissions = 0700")
                appendLine("dynamic_library_path = '$libEscaped'")
                appendLine("shared_memory_type = mmap")
                appendLine("dynamic_shared_memory_type = mmap")
                appendLine("shared_buffers = '16MB'")
                appendLine("max_connections = 32")
                appendLine("log_min_messages = warning")
            },
            StandardCharsets.UTF_8,
        )
    }

    private fun startLogReader(proc: Process) {
        Thread({
            try {
                BufferedReader(InputStreamReader(proc.inputStream, StandardCharsets.UTF_8)).use { reader ->
                    var line: String?
                    while (reader.readLine().also { line = it } != null) {
                        synchronized(recentLogs) {
                            if (recentLogs.size >= 80) recentLogs.removeFirst()
                            recentLogs.addLast(line!!)
                        }
                    }
                }
            } catch (_: Throwable) {
            }
        }, "pg-log-reader").apply {
            isDaemon = true
            start()
        }
    }

    private fun readVerifiedPid(): Int? {
        val pidFile = File(dataDir, "postmaster.pid")
        val rawPid = if (pidFile.isFile) {
            runCatching { pidFile.readLines().firstOrNull()?.trim()?.toInt() }.getOrNull()
        } else {
            null
        }
        return rawPid?.takeIf { it > 0 && isOwnedPostgresProcess(it) }
    }

    private fun awaitProcessExit(proc: Process, verifiedPgPid: Int?) {
        try {
            if (!proc.waitFor(4, TimeUnit.SECONDS)) {
                if (verifiedPgPid != null && isOwnedPostgresProcess(verifiedPgPid)) {
                    PtyBridge.nativeSignalPid(verifiedPgPid, PtyBridge.SIGKILL)
                }
                proc.destroyForcibly()
                proc.waitFor(1, TimeUnit.SECONDS)
            }
        } catch (_: InterruptedException) {
            if (verifiedPgPid != null && isOwnedPostgresProcess(verifiedPgPid)) {
                PtyBridge.nativeSignalPid(verifiedPgPid, PtyBridge.SIGKILL)
            }
            proc.destroyForcibly()
            Thread.currentThread().interrupt()
        }
    }

    private fun awaitPidExit(verifiedPgPid: Int) {
        val deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(4)
        while (System.nanoTime() < deadline && isOwnedPostgresProcess(verifiedPgPid)) {
            try {
                Thread.sleep(50)
            } catch (_: InterruptedException) {
                Thread.currentThread().interrupt()
                break
            }
        }
        if (isOwnedPostgresProcess(verifiedPgPid)) {
            PtyBridge.nativeSignalPid(verifiedPgPid, PtyBridge.SIGKILL)
            val killDeadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(1)
            while (System.nanoTime() < killDeadline && isOwnedPostgresProcess(verifiedPgPid)) {
                try {
                    Thread.sleep(50)
                } catch (_: InterruptedException) {
                    Thread.currentThread().interrupt()
                    break
                }
            }
        }
    }

    private fun checkNotCancelled(isCancelled: () -> Boolean) {
        if (isCancelled()) {
            throw SubprocessRunner.SubprocessCancelledException("Inicialização do PostgreSQL cancelada.")
        }
    }

    fun stop(): Unit = synchronized(LOCK) {
        val proc = pgProcess
        pgProcess = null
        if (geracao == 0L || geracao != dono) {
            // Outra instância já assumiu o cluster (Activity recriada durante a partida).
            // O postmaster.pid e as pastas são dela; aqui só sobra o próprio processo, se houver.
            if (proc != null && proc.isAlive) proc.destroy()
            return@synchronized
        }
        dono = 0L

        val verifiedPgPid = readVerifiedPid()

        if (verifiedPgPid != null) {
            // SIGINT realiza o fast shutdown limpo do PostgreSQL (equivalente a pg_ctl -m fast stop).
            PtyBridge.nativeSignalPid(verifiedPgPid, PtyBridge.SIGINT)
        } else if (proc != null && proc.isAlive) {
            proc.destroy()
        }

        if (proc != null) {
            awaitProcessExit(proc, verifiedPgPid)
        } else if (verifiedPgPid != null) {
            awaitPidExit(verifiedPgPid)
        }

        dataDir.deleteRecursively()
        sockDir.deleteRecursively()
        tmpDir.deleteRecursively()
    }

    private fun isOwnedPostgresProcess(pid: Int): Boolean {
        val cmdlineFile = File("/proc/$pid/cmdline")
        if (!cmdlineFile.isFile) return false
        return runCatching {
            val raw = cmdlineFile.readBytes()
            if (raw.isEmpty()) return@runCatching false
            val text = String(raw, StandardCharsets.UTF_8).replace('\u0000', ' ')
            text.contains("libpostgres.so") && text.contains(dataDir.absolutePath)
        }.getOrDefault(false)
    }

    private fun waitUntilAcceptingConnections(proc: Process, isCancelled: () -> Boolean) {
        val deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(12)
        var lastOutput = ""
        while (System.nanoTime() < deadline) {
            checkNotCancelled(isCancelled)
            if (!proc.isAlive) {
                throw IllegalStateException("PostgreSQL encerrou durante a inicialização.\n${tailLogs()}")
            }
            val probe = SubprocessRunner.runWithTimeout(
                cmd = listOf(
                    File(nativeLibDir, "libpsql.so").absolutePath,
                    "-X",
                    "-h", sockDir.absolutePath,
                    "-U", "postgres",
                    "-d", "postgres",
                    "-tAc", "SELECT 1",
                ),
                env = pgEnvironment(),
                cwd = shareDir,
                timeoutMs = 4_000L,
                isCancelled = isCancelled,
            )
            if (probe.exitCode == 0) {
                return
            }
            lastOutput = probe.output
            if (probe.output.contains("starting up", ignoreCase = true) ||
                probe.output.contains("Connection refused", ignoreCase = true) ||
                probe.output.contains("No such file or directory", ignoreCase = true)
            ) {
                Thread.sleep(150)
                continue
            }
            break
        }
        throw IllegalStateException(
            "PostgreSQL não ficou pronto para conexões locais:\n$lastOutput\n${tailLogs()}",
        )
    }

    private fun waitUntilSocketReady(proc: Process, isCancelled: () -> Boolean) {
        val socketFile = File(sockDir, ".s.PGSQL.5432")
        val deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(15)
        while (System.nanoTime() < deadline) {
            checkNotCancelled(isCancelled)
            if (!proc.isAlive) {
                throw IllegalStateException("PostgreSQL encerrou ao iniciar (código ${proc.exitValue()}).\n${tailLogs()}")
            }
            if (socketFile.exists()) {
                return
            }
            Thread.sleep(100)
        }
        throw IllegalStateException("Tempo esgotado aguardando o socket Unix do PostgreSQL.\n${tailLogs()}")
    }

    private fun ensurePgShareExtracted(onProgress: (String) -> Unit) {
        val stampFile = File(shareDir, ".extract-stamp")
        val expectedStamp = buildString {
            val pkg = context.packageManager.getPackageInfo(context.packageName, 0)
            val version = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
                pkg.longVersionCode
            } else {
                @Suppress("DEPRECATION")
                pkg.versionCode.toLong()
            }
            append(version)
            append(':')
            append(pkg.lastUpdateTime)
        }
        if (stampFile.isFile && runCatching { stampFile.readText().trim() }.getOrNull() == expectedStamp &&
            File(shareDir, "bootstrap.sql").isFile &&
            File(shareDir, "db/guard.sql").isFile
        ) {
            return
        }

        onProgress("Extraindo recursos do PostgreSQL 17 (primeira execução)…")
        shareDir.deleteRecursively()
        shareDir.mkdirs()

        val canonicalRoot = shareDir.canonicalPath + File.separator
        val buffer = ByteArray(16 * 1024)
        context.assets.open("pgshare.zip").use { raw ->
            ZipInputStream(BufferedInputStream(raw)).use { zis ->
                while (true) {
                    val entry = zis.nextEntry ?: break
                    val target = File(shareDir, entry.name)
                    val canonicalTarget = target.canonicalPath
                    if (!canonicalTarget.startsWith(canonicalRoot)) {
                        throw SecurityException("Entrada ZIP fora do diretório de destino: ${entry.name}")
                    }
                    if (entry.isDirectory) {
                        target.mkdirs()
                    } else {
                        target.parentFile?.mkdirs()
                        BufferedOutputStream(FileOutputStream(target)).use { out ->
                            while (true) {
                                val read = zis.read(buffer)
                                if (read <= 0) break
                                out.write(buffer, 0, read)
                            }
                        }
                    }
                    zis.closeEntry()
                }
            }
        }
        stampFile.writeText(expectedStamp, StandardCharsets.UTF_8)
    }

    private fun ensurePrivateDir(dir: File) {
        if (!dir.exists()) {
            dir.mkdirs()
        }
        PtyBridge.nativeChmod(dir.absolutePath, 0b111_000_000) // 0700
    }

    private fun recreatePrivateDir(dir: File) {
        dir.deleteRecursively()
        dir.mkdirs()
        PtyBridge.nativeChmod(dir.absolutePath, 0b111_000_000) // 0700
    }

    private companion object {
        // Uma Activity recriada ganha um PostgresRuntime novo enquanto o onDestroy da anterior
        // ainda chama stop() em outra thread. O travamento e o dono valem para o processo todo.
        val LOCK = Any()
        var ultimaGeracao = 0L
        var dono = 0L
    }

    private fun tailLogs(): String = synchronized(recentLogs) {
        if (recentLogs.isEmpty()) "(sem saída do PostgreSQL)" else recentLogs.joinToString("\n")
    }
}
