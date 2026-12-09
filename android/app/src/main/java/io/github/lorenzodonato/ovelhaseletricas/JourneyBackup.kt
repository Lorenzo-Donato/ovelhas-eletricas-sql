package io.github.lorenzodonato.ovelhaseletricas

import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.ByteArrayInputStream
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.InputStream
import java.io.OutputStream
import java.nio.charset.StandardCharsets
import java.util.zip.ZipEntry
import java.util.zip.ZipInputStream
import java.util.zip.ZipOutputStream

object JourneyBackup {
    // Limites unificados de exportação e importação, alinhados ao teto de 64 MiB por save do motor C++
    // e 128 KiB por desafio personalizado (.ovdesafio).
    const val MAX_SINGLE_SAVE_BYTES: Long = 64L * 1024 * 1024
    const val MAX_CUSTOM_CHALLENGE_BYTES: Long = 128L * 1024
    const val MAX_META_FILE_BYTES: Long = 64L * 1024
    const val MAX_BACKUP_ENTRIES: Int = 256
    const val MAX_BACKUP_TOTAL_UNCOMPRESSED_BYTES: Long = 128L * 1024 * 1024
    const val MAX_BACKUP_ARCHIVE_BYTES: Long = 128L * 1024 * 1024

    interface ContentValidator {
        /** Retorna null se o save for integralmente válido no parser do motor C++, ou mensagem de erro. */
        fun validateSave(file: File): String?

        /** Retorna null se o desafio .ovdesafio for integralmente válido no parser do motor C++, ou mensagem de erro. */
        fun validateChallenge(file: File): String?
    }

    data class ImportResult(
        val fileCount: Int,
        val isFullArchive: Boolean,
    )

    /**
     * Fecha uma importação que o sistema matou no meio da troca de pastas. Se os saves antigos
     * já tinham sido movidos para o lado e o novo ainda não tinha entrado, eles voltam para o lugar;
     * sobras de staging são apagadas. Roda antes de o motor abrir o save. Devolve true se restaurou.
     */
    fun recoverInterruptedImport(saveDir: File): Boolean {
        var restored = false
        val parent = saveDir.parentFile
        if (parent != null) {
            val staging = File(parent, "${saveDir.name}.import.staging")
            val backupPrev = File(parent, "${saveDir.name}.import.prev")
            if (!saveDir.exists() && backupPrev.exists()) {
                restored = backupPrev.renameTo(saveDir)
            }
            if (saveDir.exists()) backupPrev.deleteRecursively()
            staging.deleteRecursively()
            File(parent, "${saveDir.name}.import.payload.tmp").delete()
        }
        val target = File(saveDir, ".ovelhas-save")
        val backupOld = File(saveDir, ".ovelhas-save.rollback.tmp")
        if (!target.exists() && backupOld.exists()) {
            restored = backupOld.renameTo(target) || restored
        }
        if (target.exists()) backupOld.delete()
        File(saveDir, ".ovelhas-save.staged.tmp").delete()
        return restored
    }

    fun hasBackupableData(saveDir: File): Boolean = collectBackupFiles(saveDir).isNotEmpty()

    fun collectBackupFiles(saveDir: File): List<Pair<String, File>> {
        if (!saveDir.isDirectory) return emptyList()
        val result = ArrayList<Pair<String, File>>()
        val baseCanonical = saveDir.canonicalFile

        fun walk(dir: File, prefix: String) {
            val children = dir.listFiles()?.sortedBy { it.name } ?: return
            for (child in children) {
                val rel = if (prefix.isEmpty()) child.name else "$prefix/${child.name}"
                if (child.isDirectory) {
                    if (child.canonicalFile.parentFile == dir.canonicalFile &&
                        (rel == ".ovelhas-save.jornadas" || rel == "desafios-custom")
                    ) {
                        walk(child, rel)
                    }
                } else if (child.isFile && child.length() > 0L && isAllowedBackupPath(rel)) {
                    val canonicalChild = child.canonicalFile
                    if (canonicalChild.path.startsWith(baseCanonical.path + File.separator)) {
                        result.add(rel to child)
                    }
                }
            }
        }

        walk(saveDir, "")
        return result
    }

    fun isAllowedBackupPath(path: String): Boolean {
        if (path.isEmpty() || path.startsWith("/") || path.contains('\\') || path.contains('\u0000')) {
            return false
        }
        val parts = path.split('/')
        if (parts.any { it.isEmpty() || it == "." || it == ".." }) {
            return false
        }
        return when {
            path == ".ovelhas-save" || path == ".ovelhas-save.idioma" -> true
            parts.size == 2 && parts[0] == ".ovelhas-save.jornadas" -> {
                val name = parts[1]
                name == "atual" ||
                    (name.endsWith(".save") && name.length > ".save".length &&
                        name.substringBeforeLast(".save").all { it.isDigit() })
            }
            parts.size == 2 && parts[0] == "desafios-custom" -> {
                val name = parts[1]
                name.endsWith(".ovdesafio") && name.length > ".ovdesafio".length &&
                    name.substringBeforeLast(".ovdesafio").all { it.isLetterOrDigit() || it == '-' || it == '_' }
            }
            else -> false
        }
    }

    fun maxBytesForPath(relPath: String, maxSingleSaveBytes: Long = MAX_SINGLE_SAVE_BYTES): Long = when {
        isSavePath(relPath) -> maxSingleSaveBytes
        isChallengePath(relPath) -> MAX_CUSTOM_CHALLENGE_BYTES
        else -> MAX_META_FILE_BYTES
    }

    fun isSavePath(relPath: String): Boolean =
        relPath == ".ovelhas-save" ||
            (relPath.startsWith(".ovelhas-save.jornadas/") && relPath.endsWith(".save"))

    fun isChallengePath(relPath: String): Boolean =
        relPath.startsWith("desafios-custom/") && relPath.endsWith(".ovdesafio")

    fun exportToZip(
        saveDir: File,
        output: OutputStream,
        maxEntries: Int = MAX_BACKUP_ENTRIES,
        maxSingleSaveBytes: Long = MAX_SINGLE_SAVE_BYTES,
        maxTotalUncompressedBytes: Long = MAX_BACKUP_TOTAL_UNCOMPRESSED_BYTES,
    ): Int {
        val files = collectBackupFiles(saveDir)
        if (files.isEmpty()) {
            throw IllegalStateException("Nenhuma jornada ou desafio encontrado para exportar.")
        }
        if (files.size > maxEntries) {
            throw IllegalArgumentException(
                "O backup excede o limite de $maxEntries arquivos (encontrados ${files.size}).",
            )
        }
        var totalSize = 0L
        for ((relPath, file) in files) {
            val len = file.length()
            val fileLimit = maxBytesForPath(relPath, maxSingleSaveBytes)
            if (len > fileLimit) {
                throw IllegalArgumentException(
                    "O arquivo '$relPath' excede o limite permitido de ${formatMiB(fileLimit)} para exportação.",
                )
            }
            totalSize += len
            if (totalSize > maxTotalUncompressedBytes) {
                throw IllegalArgumentException(
                    "O tamanho total do backup excede o limite unificado de ${formatMiB(maxTotalUncompressedBytes)}.",
                )
            }
        }

        ZipOutputStream(BufferedOutputStream(output)).use { zos ->
            val buf = ByteArray(16 * 1024)
            for ((relPath, file) in files) {
                val entry = ZipEntry(relPath)
                entry.time = file.lastModified()
                zos.putNextEntry(entry)
                BufferedInputStream(FileInputStream(file)).use { input ->
                    while (true) {
                        val n = input.read(buf)
                        if (n <= 0) break
                        zos.write(buf, 0, n)
                    }
                }
                zos.closeEntry()
            }
            zos.flush()
        }
        return files.size
    }

    fun isZipHeader(header: ByteArray, len: Int): Boolean =
        len >= 4 &&
            header[0] == 0x50.toByte() &&
            header[1] == 0x4B.toByte() &&
            header[2] == 0x03.toByte() &&
            header[3] == 0x04.toByte()

    fun isZipPayload(raw: ByteArray): Boolean = isZipHeader(raw, raw.size)

    fun importFromBytes(
        saveDir: File,
        raw: ByteArray,
        validator: ContentValidator,
        beforeSwap: () -> Unit = {},
        beforeCommitHook: () -> Unit = {},
        maxEntries: Int = MAX_BACKUP_ENTRIES,
        maxSingleSaveBytes: Long = MAX_SINGLE_SAVE_BYTES,
        maxTotalUncompressedBytes: Long = MAX_BACKUP_TOTAL_UNCOMPRESSED_BYTES,
        maxArchiveBytes: Long = MAX_BACKUP_ARCHIVE_BYTES,
    ): ImportResult = importFromStream(
        saveDir = saveDir,
        input = ByteArrayInputStream(raw),
        validator = validator,
        beforeSwap = beforeSwap,
        beforeCommitHook = beforeCommitHook,
        maxEntries = maxEntries,
        maxSingleSaveBytes = maxSingleSaveBytes,
        maxTotalUncompressedBytes = maxTotalUncompressedBytes,
        maxArchiveBytes = maxArchiveBytes,
    )

    /**
     * Restaura um backup (.zip completo ou save legado individual) via streaming em disco:
     * 1. Copia a entrada respeitando o teto de tamanho (sem estourar heap).
     * 2. Extrai/prepara em diretório de staging e valida INTEGRALMENTE todos os saves e desafios
     *    pelo parser real do motor C++ (ContentValidator) ANTES de tocar nos dados existentes.
     * 3. Executa `beforeSwap` (para encerrar o processo do jogo com segurança) e troca os diretórios
     *    com rollback automático caso qualquer etapa falhe.
     */
    fun importFromStream(
        saveDir: File,
        input: InputStream,
        validator: ContentValidator,
        beforeSwap: () -> Unit = {},
        beforeCommitHook: () -> Unit = {},
        maxEntries: Int = MAX_BACKUP_ENTRIES,
        maxSingleSaveBytes: Long = MAX_SINGLE_SAVE_BYTES,
        maxTotalUncompressedBytes: Long = MAX_BACKUP_TOTAL_UNCOMPRESSED_BYTES,
        maxArchiveBytes: Long = MAX_BACKUP_ARCHIVE_BYTES,
    ): ImportResult {
        val parent = saveDir.parentFile
            ?: throw IllegalStateException("Diretório pai de saves indisponível.")
        parent.mkdirs()

        val payloadTmp = File(parent, "${saveDir.name}.import.payload.tmp")
        payloadTmp.delete()
        val magic = ByteArray(4)
        var magicLen = 0
        var payloadBytes = 0L

        try {
            BufferedOutputStream(FileOutputStream(payloadTmp)).use { out ->
                val buf = ByteArray(16 * 1024)
                while (true) {
                    val n = input.read(buf)
                    if (n <= 0) break
                    payloadBytes += n
                    if (payloadBytes > maxArchiveBytes) {
                        throw IllegalArgumentException(
                            "O arquivo de backup excede o limite máximo permitido de ${formatMiB(maxArchiveBytes)}.",
                        )
                    }
                    if (magicLen < magic.size) {
                        val take = minOf(n, magic.size - magicLen)
                        System.arraycopy(buf, 0, magic, magicLen, take)
                        magicLen += take
                    }
                    out.write(buf, 0, n)
                }
                out.flush()
            }

            if (payloadBytes == 0L) {
                throw IllegalArgumentException("Arquivo de backup vazio.")
            }

            return if (isZipHeader(magic, magicLen)) {
                importZipArchive(
                    saveDir = saveDir,
                    zipFile = payloadTmp,
                    validator = validator,
                    beforeSwap = beforeSwap,
                    beforeCommitHook = beforeCommitHook,
                    maxEntries = maxEntries,
                    maxSingleSaveBytes = maxSingleSaveBytes,
                    maxTotalUncompressedBytes = maxTotalUncompressedBytes,
                )
            } else {
                importLegacySingleSave(
                    saveDir = saveDir,
                    payloadFile = payloadTmp,
                    payloadBytes = payloadBytes,
                    validator = validator,
                    beforeSwap = beforeSwap,
                    beforeCommitHook = beforeCommitHook,
                    maxSingleSaveBytes = maxSingleSaveBytes,
                )
            }
        } finally {
            payloadTmp.delete()
        }
    }

    private fun importLegacySingleSave(
        saveDir: File,
        payloadFile: File,
        payloadBytes: Long,
        validator: ContentValidator,
        beforeSwap: () -> Unit,
        beforeCommitHook: () -> Unit,
        maxSingleSaveBytes: Long,
    ): ImportResult {
        if (payloadBytes > maxSingleSaveBytes) {
            throw IllegalArgumentException(
                "O arquivo de save excede o limite de ${formatMiB(maxSingleSaveBytes)} aceito pelo motor.",
            )
        }
        val err = validator.validateSave(payloadFile)
        if (err != null) {
            throw IllegalArgumentException("Save inválido ou corrompido: $err")
        }

        beforeSwap()
        saveDir.mkdirs()
        val target = File(saveDir, ".ovelhas-save")
        val backupOld = File(saveDir, ".ovelhas-save.rollback.tmp")
        val staged = File(saveDir, ".ovelhas-save.staged.tmp")
        backupOld.delete()
        staged.delete()

        var movedOld = false
        try {
            payloadFile.copyTo(staged, overwrite = true)
            if (target.exists()) {
                if (!target.renameTo(backupOld)) {
                    throw IllegalStateException("Não foi possível proteger o save anterior antes da substituição.")
                }
                movedOld = true
            }
            beforeCommitHook()
            if (!staged.renameTo(target)) {
                throw IllegalStateException("Falha ao gravar o save importado.")
            }
            backupOld.delete()
            return ImportResult(fileCount = 1, isFullArchive = false)
        } catch (t: Throwable) {
            staged.delete()
            if (movedOld && !target.exists() && backupOld.exists()) {
                backupOld.renameTo(target)
            }
            throw t
        }
    }

    private fun importZipArchive(
        saveDir: File,
        zipFile: File,
        validator: ContentValidator,
        beforeSwap: () -> Unit,
        beforeCommitHook: () -> Unit,
        maxEntries: Int,
        maxSingleSaveBytes: Long,
        maxTotalUncompressedBytes: Long,
    ): ImportResult {
        val parent = saveDir.parentFile
            ?: throw IllegalStateException("Diretório pai de saves indisponível.")
        val staging = File(parent, "${saveDir.name}.import.staging")
        val backupPrev = File(parent, "${saveDir.name}.import.prev")
        staging.deleteRecursively()
        if (!staging.mkdirs()) {
            throw IllegalStateException("Não foi possível criar diretório temporário de importação.")
        }

        var movedOld = false
        try {
            val canonicalStaging = staging.canonicalPath + File.separator
            var entriesCount = 0
            var totalUncompressed = 0L
            val extractedFiles = LinkedHashMap<String, File>()
            val buf = ByteArray(16 * 1024)

            ZipInputStream(BufferedInputStream(FileInputStream(zipFile))).use { zis ->
                while (true) {
                    val entry = zis.nextEntry ?: break
                    val trimmedDir = entry.name.trimEnd('/')
                    if (entry.isDirectory) {
                        if (trimmedDir != ".ovelhas-save.jornadas" && trimmedDir != "desafios-custom") {
                            throw SecurityException("Diretório não permitido no backup: ${entry.name}")
                        }
                        zis.closeEntry()
                        continue
                    }

                    entriesCount += 1
                    if (entriesCount > maxEntries) {
                        throw IllegalArgumentException(
                            "O backup excede o limite permitido de $maxEntries arquivos.",
                        )
                    }
                    if (!isAllowedBackupPath(entry.name)) {
                        throw SecurityException("Entrada não permitida no backup: ${entry.name}")
                    }
                    if (extractedFiles.containsKey(entry.name)) {
                        throw IllegalArgumentException("Entrada duplicada no backup: ${entry.name}")
                    }

                    val target = File(staging, entry.name)
                    val canonicalTarget = target.canonicalPath
                    if (!canonicalTarget.startsWith(canonicalStaging)) {
                        throw SecurityException("Tentativa de escape de diretório no backup: ${entry.name}")
                    }
                    target.parentFile?.mkdirs()

                    val perFileCap = maxBytesForPath(entry.name, maxSingleSaveBytes)
                    var entryBytes = 0L
                    BufferedOutputStream(FileOutputStream(target)).use { out ->
                        while (true) {
                            val n = zis.read(buf)
                            if (n <= 0) break
                            entryBytes += n
                            totalUncompressed += n
                            if (entryBytes > perFileCap) {
                                throw IllegalArgumentException(
                                    "O arquivo '${entry.name}' excede o limite de ${formatMiB(perFileCap)}.",
                                )
                            }
                            if (totalUncompressed > maxTotalUncompressedBytes) {
                                throw IllegalArgumentException(
                                    "O backup descompactado excede o limite máximo de ${formatMiB(maxTotalUncompressedBytes)}.",
                                )
                            }
                            out.write(buf, 0, n)
                        }
                        out.flush()
                    }
                    if (entryBytes == 0L) {
                        throw IllegalArgumentException("Arquivo vazio no backup: ${entry.name}")
                    }
                    extractedFiles[entry.name] = target
                    zis.closeEntry()
                }
            }

            if (extractedFiles.isEmpty()) {
                throw IllegalArgumentException("O arquivo ZIP não contém arquivos válidos.")
            }

            // Validação integral de TODOS os arquivos extraídos no staging antes de tocar em saveDir.
            var hasValidContent = false
            for ((relPath, target) in extractedFiles) {
                when {
                    isSavePath(relPath) -> {
                        val err = validator.validateSave(target)
                        if (err != null) {
                            throw IllegalArgumentException("Jornada inválida no backup ($relPath): $err")
                        }
                        hasValidContent = true
                    }
                    isChallengePath(relPath) -> {
                        val err = validator.validateChallenge(target)
                        if (err != null) {
                            throw IllegalArgumentException("Desafio inválido no backup ($relPath): $err")
                        }
                        hasValidContent = true
                    }
                    relPath == ".ovelhas-save.idioma" -> {
                        val lang = target.readText(StandardCharsets.UTF_8).trim()
                        if (lang != "pt" && lang != "en") {
                            throw IllegalArgumentException("Preferência de idioma inválida no backup.")
                        }
                    }
                    relPath == ".ovelhas-save.jornadas/atual" -> {
                        val activeNum = target.readText(StandardCharsets.UTF_8).trim().toIntOrNull()
                        if (activeNum == null || activeNum <= 0) {
                            throw IllegalArgumentException("Índice de jornada ativa inválido no backup.")
                        }
                        val expectedRel = if (activeNum == 1) ".ovelhas-save" else ".ovelhas-save.jornadas/$activeNum.save"
                        if (!extractedFiles.containsKey(expectedRel)) {
                            throw IllegalArgumentException(
                                "O índice de jornada ativa ($activeNum) aponta para um save ausente no backup.",
                            )
                        }
                    }
                }
            }

            if (!hasValidContent) {
                throw IllegalArgumentException("O ZIP não contém nenhuma jornada ou desafio válido.")
            }

            // Só interrompe o jogo e toca nos dados existentes após validação integral bem-sucedida.
            beforeSwap()

            backupPrev.deleteRecursively()
            if (saveDir.exists()) {
                if (!saveDir.renameTo(backupPrev)) {
                    throw IllegalStateException("Não foi possível proteger os saves anteriores antes da restauração.")
                }
                movedOld = true
            }
            beforeCommitHook()
            if (!staging.renameTo(saveDir)) {
                throw IllegalStateException("Falha ao aplicar o backup importado.")
            }
            backupPrev.deleteRecursively()
            return ImportResult(fileCount = extractedFiles.size, isFullArchive = true)
        } catch (t: Throwable) {
            staging.deleteRecursively()
            if (movedOld && !saveDir.exists() && backupPrev.exists()) {
                backupPrev.renameTo(saveDir)
            }
            throw t
        }
    }

    fun normalizeTerminalSql(raw: String): String =
        raw.replace("\r\n", "\n").replace("\r", "\n")

    private fun formatMiB(bytes: Long): String =
        if (bytes >= 1024L * 1024L) {
            "${bytes / (1024L * 1024L)} MiB"
        } else {
            "${bytes / 1024L} KiB"
        }
}
