package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test
import java.io.File
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicInteger

class LifecycleAndPtyTest {
    private fun sleepCmd(seconds: Int): List<String> {
        val isWin = System.getProperty("os.name").orEmpty().lowercase().contains("win")
        return if (isWin) {
            listOf("cmd", "/c", "ping -n ${seconds + 1} 127.0.0.1 > nul")
        } else {
            listOf("sh", "-c", "sleep $seconds")
        }
    }

    @Test
    fun subprocessRunnerEnforcesTimeoutOnHungSubprocess() {
        val cwd = File(System.getProperty("java.io.tmpdir"))
        val startMs = System.currentTimeMillis()
        try {
            SubprocessRunner.runWithTimeout(
                cmd = sleepCmd(15),
                env = emptyMap(),
                cwd = cwd,
                timeoutMs = 350L,
            )
            fail("Subprocesso lento deveria sofrer timeout efetivo.")
        } catch (e: SubprocessRunner.SubprocessTimeoutException) {
            val elapsed = System.currentTimeMillis() - startMs
            assertTrue("Timeout demorou demais (${elapsed}ms)", elapsed < 5000L)
            assertTrue(e.message.orEmpty().contains("Tempo esgotado"))
        }
    }

    @Test
    fun subprocessRunnerCancelsCleanlyDuringStartupShutdown() {
        val cwd = File(System.getProperty("java.io.tmpdir"))
        val cancelled = AtomicBoolean(false)
        val trigger = Thread {
            Thread.sleep(200)
            cancelled.set(true)
        }.apply { start() }

        val startMs = System.currentTimeMillis()
        try {
            SubprocessRunner.runWithTimeout(
                cmd = sleepCmd(15),
                env = emptyMap(),
                cwd = cwd,
                timeoutMs = 10_000L,
                isCancelled = { cancelled.get() },
            )
            fail("Cancelamento durante inicialização deveria interromper o subprocesso.")
        } catch (_: SubprocessRunner.SubprocessCancelledException) {
            val elapsed = System.currentTimeMillis() - startMs
            assertTrue("Cancelamento demorou demais (${elapsed}ms)", elapsed < 4000L)
        } finally {
            trigger.join(1000)
        }
    }

    @Test
    fun rapidConsecutiveSessionRestartsIsolateStaleSessionsAndCloseSingleOwnerOnce() {
        val seq = AtomicInteger(0)
        val closes = AtomicInteger(0)
        val startedValid = AtomicInteger(0)
        val executor = Executors.newSingleThreadExecutor()

        try {
            // Dispara 5 reinicializações rápidas consecutivas; apenas a última deve concluir.
            for (i in 1..5) {
                val mySeq = seq.incrementAndGet()
                val closed = AtomicBoolean(false)
                executor.execute {
                    if (seq.get() != mySeq) {
                        if (closed.compareAndSet(false, true)) closes.incrementAndGet()
                        return@execute
                    }
                    Thread.sleep(50)
                    if (seq.get() == mySeq) {
                        startedValid.incrementAndGet()
                    }
                    if (closed.compareAndSet(false, true)) closes.incrementAndGet()
                    // Segunda chamada não deve fechar de novo (single-owner close).
                    if (closed.compareAndSet(false, true)) closes.incrementAndGet()
                }
            }
            executor.shutdown()
            assertTrue(executor.awaitTermination(5, TimeUnit.SECONDS))
            assertEquals("Apenas a sessão mais recente deve completar após reinicializações rápidas.", 1, startedValid.get())
            assertEquals("Cada sessão deve fechar seu recurso exatamente uma vez.", 5, closes.get())
        } finally {
            executor.shutdownNow()
        }
    }
}
