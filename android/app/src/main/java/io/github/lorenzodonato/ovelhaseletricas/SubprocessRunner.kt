package io.github.lorenzodonato.ovelhaseletricas

import java.io.File
import java.io.InputStreamReader
import java.nio.charset.StandardCharsets
import java.util.concurrent.TimeUnit

object SubprocessRunner {
    data class CmdResult(
        val exitCode: Int,
        val output: String,
    )

    class SubprocessTimeoutException(message: String) : IllegalStateException(message)
    class SubprocessCancelledException(message: String) : IllegalStateException(message)

    fun runWithTimeout(
        cmd: List<String>,
        env: Map<String, String>,
        cwd: File,
        timeoutMs: Long,
        maxOutputChars: Int = 16_384,
        isCancelled: () -> Boolean = { false },
    ): CmdResult {
        if (isCancelled()) {
            throw SubprocessCancelledException("Operação cancelada antes de iniciar o subprocesso.")
        }
        val pb = ProcessBuilder(cmd)
        pb.directory(cwd)
        pb.redirectErrorStream(true)
        pb.environment().putAll(env)
        val proc = try {
            pb.start()
        } catch (e: java.io.IOException) {
            throw java.io.IOException("${e.message} [${diagnosticoDeExec(cmd.first(), cwd)}]", e)
        }

        val sb = StringBuilder()
        val readerThread = Thread({
            try {
                InputStreamReader(proc.inputStream, StandardCharsets.UTF_8).use { reader ->
                    val buf = CharArray(2048)
                    while (true) {
                        val n = reader.read(buf)
                        if (n <= 0) break
                        synchronized(sb) {
                            if (sb.length < maxOutputChars) {
                                val take = minOf(n, maxOutputChars - sb.length)
                                sb.append(buf, 0, take)
                            }
                        }
                    }
                }
            } catch (_: Throwable) {
            }
        }, "subproc-reader").apply {
            isDaemon = true
            start()
        }

        val deadline = System.nanoTime() + TimeUnit.MILLISECONDS.toNanos(timeoutMs.coerceAtLeast(100L))
        try {
            while (true) {
                if (isCancelled()) {
                    terminateSubprocess(proc, readerThread)
                    throw SubprocessCancelledException("Subprocesso cancelado durante encerramento ou reinicialização.")
                }
                val remainingMs = TimeUnit.NANOSECONDS.toMillis(deadline - System.nanoTime())
                if (remainingMs <= 0L) {
                    terminateSubprocess(proc, readerThread)
                    val partial = synchronized(sb) { sb.toString().trim() }
                    throw SubprocessTimeoutException(
                        "Tempo esgotado (${timeoutMs} ms) aguardando ${File(cmd.first()).name}" +
                            if (partial.isNotEmpty()) ":\n$partial" else ".",
                    )
                }
                val slice = minOf(remainingMs, 100L)
                if (proc.waitFor(slice, TimeUnit.MILLISECONDS)) {
                    break
                }
            }
            readerThread.join(1500)
            if (readerThread.isAlive) {
                runCatching { proc.inputStream.close() }
                readerThread.join(500)
            }
            val output = synchronized(sb) { sb.toString().trim() }
            return CmdResult(proc.exitValue(), output)
        } catch (ie: InterruptedException) {
            terminateSubprocess(proc, readerThread)
            Thread.currentThread().interrupt()
            throw SubprocessCancelledException("Execução de subprocesso interrompida.")
        }
    }

    private fun terminateSubprocess(proc: Process, readerThread: Thread) {
        runCatching { proc.destroy() }
        runCatching {
            if (!proc.waitFor(800, TimeUnit.MILLISECONDS)) {
                proc.destroyForcibly()
                proc.waitFor(800, TimeUnit.MILLISECONDS)
            }
        }
        runCatching { proc.inputStream.close() }
        runCatching { readerThread.join(800) }
    }

    // Um exec que falha com ENOENT não diz se faltou o binário, o interpretador ELF ou a pasta de trabalho.
    // Este resumo vai junto da mensagem para que a falha seja diagnosticável no aparelho e no CI.
    internal fun diagnosticoDeExec(programa: String, cwd: File): String {
        val bin = File(programa)
        val cabecalho = runCatching {
            bin.inputStream().use { input -> ByteArray(4).also { input.read(it) } }
        }.getOrNull()
        val elf = cabecalho != null && cabecalho.contentEquals(byteArrayOf(0x7f, 'E'.code.toByte(), 'L'.code.toByte(), 'F'.code.toByte()))
        return "bin existe=${bin.exists()} exec=${bin.canExecute()} tamanho=${bin.length()} elf=$elf; " +
            "cwd existe=${cwd.exists()} dir=${cwd.isDirectory}"
    }
}
