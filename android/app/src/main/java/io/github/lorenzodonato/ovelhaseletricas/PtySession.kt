package io.github.lorenzodonato.ovelhaseletricas

import java.util.concurrent.atomic.AtomicBoolean

// Descritor do pseudoterminal do jogo. Toda operação no fd passa pelo mesmo lock da Activity,
// para que escrita, redimensionamento e fechamento nunca se cruzem.
internal class PtySession(val fd: Int, val pid: Int, private val lock: Any) {
    val closing = AtomicBoolean(false)
    private val fdClosed = AtomicBoolean(false)

    @Volatile
    var readerThread: Thread? = null

    fun write(bytes: ByteArray) {
        synchronized(lock) {
            if (fdClosed.get() || closing.get()) return
            PtyBridge.nativeWrite(fd, bytes)
        }
    }

    fun resize(cols: Int, rows: Int) {
        synchronized(lock) {
            if (fdClosed.get() || closing.get()) return
            PtyBridge.nativeResize(fd, pid, cols, rows)
        }
    }

    fun sendInterrupt() {
        synchronized(lock) {
            if (fdClosed.get() || closing.get()) return
            PtyBridge.nativeWrite(fd, byteArrayOf(0x03))
            PtyBridge.nativeSignalGroup(pid, PtyBridge.SIGINT)
        }
    }

    fun closeFdOnce() {
        synchronized(lock) {
            if (fdClosed.compareAndSet(false, true)) {
                PtyBridge.nativeCloseFd(fd)
            }
        }
    }
}
