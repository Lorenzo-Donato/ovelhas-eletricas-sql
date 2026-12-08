package io.github.lorenzodonato.ovelhaseletricas

import java.io.BufferedInputStream
import java.io.BufferedOutputStream
import java.io.ByteArrayInputStream
import java.io.File
import java.io.FileOutputStream
import java.io.OutputStream
import java.nio.charset.StandardCharsets
import java.util.zip.ZipEntry
import java.util.zip.ZipInputStream
import java.util.zip.ZipOutputStream

object JourneyBackup {
    const val MAX_IMPORT_ARCHIVE_BYTES = 8 * 1024 * 1024
    const val MAX_IMPORT_UNCOMPRESSED_BYTES = 16 * 1024 * 1024
    const val MAX_IMPORT_ENTRIES = 256
    private const val MAX_LEGACY_SAVE_BYTES = 4 * 1024 * 1024

    data class ImportResult(
        val fileCount: Int,
        val isFullArchive: Boolean,
    )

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

    fun exportToZip(saveDir: File, output: OutputStream): Int {
        val files = collectBackupFiles(saveDir)
        if (files.isEmpty()) {
            throw IllegalStateException("Nenhuma jornada ou desafio encontrado para exportar.")
        }
        ZipOutputStream(BufferedOutputStream(output)).use { zos ->
            val buf = ByteArray(16 * 1024)
            for ((relPath, file) in files) {
                val entry = ZipEntry(relPath)
                entry.time = file.lastModified()
                zos.putNextEntry(entry)
                BufferedInputStream(file.inputStream()).use { input ->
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

    fun isZipPayload(raw: ByteArray): Boolean =
        raw.size >= 4 &&
            raw[0] == 0x50.toByte() &&
            raw[1] == 0x4B.toByte() &&
            raw[2] == 0x03.toByte() &&
            raw[3] == 0x04.toByte()

    fun importFromBytes(saveDir: File, raw: ByteArray): ImportResult {
        if (raw.isEmpty()) {
            throw IllegalArgumentException("Arquivo de backup vazio.")
        }
        if (isZipPayload(raw)) {
            return importZipArchive(saveDir, raw)
        }
        if (raw.size > MAX_LEGACY_SAVE_BYTES) {
            throw IllegalArgumentException("Save excede o limite de 4 MiB.")
        }
        val header = String(raw, 0, minOf(raw.size, 32), StandardCharsets.UTF_8)
        if (!header.startsWith("ovelhas-")) {
            throw IllegalArgumentException("Arquivo inválido: espere um .zip de backup ou um save 'ovelhas-'.")
        }
        saveDir.mkdirs()
        val target = File(saveDir, ".ovelhas-save")
        val tmp = File(saveDir, ".ovelhas-save.import.tmp")
        tmp.writeBytes(raw)
        if (!tmp.renameTo(target)) {
            target.writeBytes(raw)
            tmp.delete()
        }
        return ImportResult(fileCount = 1, isFullArchive = false)
    }

    private fun importZipArchive(saveDir: File, raw: ByteArray): ImportResult {
        val parent = saveDir.parentFile
            ?: throw IllegalStateException("Diretório pai de saves indisponível.")
        parent.mkdirs()
        val staging = File(parent, "${saveDir.name}.import.staging")
        val backupPrev = File(parent, "${saveDir.name}.import.prev")
        staging.deleteRecursively()
        if (!staging.mkdirs()) {
            throw IllegalStateException("Não foi possível criar diretório temporário de importação.")
        }

        try {
            val canonicalStaging = staging.canonicalPath + File.separator
            var entriesCount = 0
            var totalUncompressed = 0L
            var hasValidContent = false
            val buf = ByteArray(16 * 1024)

            ZipInputStream(ByteArrayInputStream(raw)).use { zis ->
                while (true) {
                    val entry = zis.nextEntry ?: break
                    val name = entry.name.trimEnd('/')
                    if (entry.isDirectory) {
                        if (name != ".ovelhas-save.jornadas" && name != "desafios-custom") {
                            throw SecurityException("Diretório não permitido no backup: ${entry.name}")
                        }
                        zis.closeEntry()
                        continue
                    }

                    entriesCount += 1
                    if (entriesCount > MAX_IMPORT_ENTRIES) {
                        throw IllegalArgumentException("Backup excede o limite de $MAX_IMPORT_ENTRIES arquivos.")
                    }
                    if (!isAllowedBackupPath(entry.name)) {
                        throw SecurityException("Entrada não permitida no backup: ${entry.name}")
                    }

                    val target = File(staging, entry.name)
                    val canonicalTarget = target.canonicalPath
                    if (!canonicalTarget.startsWith(canonicalStaging)) {
                        throw SecurityException("Tentativa de escape de diretório no backup: ${entry.name}")
                    }
                    target.parentFile?.mkdirs()

                    var entryBytes = 0L
                    val prefixBuf = ByteArray(32)
                    var prefixLen = 0
                    BufferedOutputStream(FileOutputStream(target)).use { out ->
                        while (true) {
                            val n = zis.read(buf)
                            if (n <= 0) break
                            totalUncompressed += n
                            entryBytes += n
                            if (totalUncompressed > MAX_IMPORT_UNCOMPRESSED_BYTES) {
                                throw IllegalArgumentException("Backup descompactado excede o limite de 16 MiB.")
                            }
                            if (prefixLen < prefixBuf.size) {
                                val copy = minOf(n, prefixBuf.size - prefixLen)
                                System.arraycopy(buf, 0, prefixBuf, prefixLen, copy)
                                prefixLen += copy
                            }
                            out.write(buf, 0, n)
                        }
                    }

                    val head = String(prefixBuf, 0, prefixLen, StandardCharsets.UTF_8)
                    val isSaveFile = entry.name == ".ovelhas-save" ||
                        (entry.name.startsWith(".ovelhas-save.jornadas/") && entry.name.endsWith(".save"))
                    val isCustomChallenge = entry.name.startsWith("desafios-custom/")
                    if (isSaveFile) {
                        if (!head.startsWith("ovelhas-")) {
                            throw IllegalArgumentException("Arquivo de jornada inválido no backup: ${entry.name}")
                        }
                        hasValidContent = true
                    } else if (isCustomChallenge) {
                        if (!head.startsWith("ovelhas-custom-")) {
                            throw IllegalArgumentException("Desafio customizado inválido no backup: ${entry.name}")
                        }
                        hasValidContent = true
                    } else if (entry.name == ".ovelhas-save.idioma") {
                        val lang = target.readText(StandardCharsets.UTF_8).trim()
                        if (lang != "pt" && lang != "en") {
                            throw IllegalArgumentException("Preferência de idioma inválida no backup.")
                        }
                    } else if (entry.name == ".ovelhas-save.jornadas/atual") {
                        val activeNum = target.readText(StandardCharsets.UTF_8).trim().toIntOrNull()
                        if (activeNum == null || activeNum <= 0) {
                            throw IllegalArgumentException("Índice de jornada ativa inválido no backup.")
                        }
                    }
                    if (entryBytes == 0L) {
                        throw IllegalArgumentException("Arquivo vazio no backup: ${entry.name}")
                    }
                    zis.closeEntry()
                }
            }

            if (entriesCount == 0 || !hasValidContent) {
                throw IllegalArgumentException("O ZIP não contém nenhuma jornada ou desafio válido.")
            }

            backupPrev.deleteRecursively()
            val movedOld = saveDir.exists() && saveDir.renameTo(backupPrev)
            if (saveDir.exists() && !movedOld) {
                throw IllegalStateException("Não foi possível preparar a substituição segura dos saves.")
            }
            if (!staging.renameTo(saveDir)) {
                if (movedOld) {
                    backupPrev.renameTo(saveDir)
                }
                throw IllegalStateException("Falha ao aplicar o backup importado.")
            }
            backupPrev.deleteRecursively()
            return ImportResult(fileCount = entriesCount, isFullArchive = true)
        } catch (t: Throwable) {
            staging.deleteRecursively()
            throw t
        }
    }

    fun normalizeTerminalSql(raw: String): String =
        raw.replace("\r\n", "\n").replace("\r", "\n")
}
