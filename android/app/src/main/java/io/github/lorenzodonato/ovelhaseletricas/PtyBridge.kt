package io.github.lorenzodonato.ovelhaseletricas

object PtyBridge {
    const val SIGINT = 2
    const val SIGKILL = 9
    const val SIGTERM = 15

    init {
        System.loadLibrary("pty_bridge")
    }

    @JvmStatic
    external fun nativeSpawnPty(
        execPath: String,
        argv: Array<String>,
        envp: Array<String>,
        workDir: String,
        cols: Int,
        rows: Int,
    ): IntArray?

    @JvmStatic
    external fun nativeRead(fd: Int, buffer: ByteArray): Int

    @JvmStatic
    external fun nativeWrite(fd: Int, data: ByteArray): Int

    @JvmStatic
    external fun nativeResize(fd: Int, pid: Int, cols: Int, rows: Int)

    @JvmStatic
    external fun nativeSignalGroup(pid: Int, sig: Int)

    @JvmStatic
    external fun nativeSignalPid(pid: Int, sig: Int)

    @JvmStatic
    external fun nativeWaitPid(pid: Int): Int

    @JvmStatic
    external fun nativeCloseFd(fd: Int)

    @JvmStatic
    external fun nativeChmod(path: String, mode: Int): Boolean
}
