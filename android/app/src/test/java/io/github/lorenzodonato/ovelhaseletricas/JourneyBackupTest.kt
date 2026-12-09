package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test
import java.io.ByteArrayOutputStream
import java.io.File
import java.nio.charset.StandardCharsets
import java.nio.file.Files
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

class JourneyBackupTest {
    private fun strictValidator(): JourneyBackup.ContentValidator = object : JourneyBackup.ContentValidator {
        override fun validateSave(file: File): String? {
            val text = file.readText(StandardCharsets.UTF_8)
            if (!text.startsWith("ovelhas-")) return "Cabeçalho ausente."
            val lines = text.lines().filter { it.isNotBlank() }
            if (lines.size < 4 || !lines.last().startsWith("idiomas ")) {
                return "Save truncado ou incompleto."
            }
            return null
        }

        override fun validateChallenge(file: File): String? {
            val text = file.readText(StandardCharsets.UTF_8)
            if (!text.startsWith("ovelhas-custom-1\n")) return "Versão inválida."
            if (!text.contains("titulo ") || !text.contains("seed ") || !text.contains("solucao ")) {
                return "Desafio customizado incompleto."
            }
            return null
        }
    }

    private fun validSavePayload(tag: String): String =
        "ovelhas-14\n0 0 0 1 0\n0 0 0 0 0 0 0 0\n0 0 0 0 0 0\n$tag\nidiomas 1 0\n"

    private fun validChallengePayload(title: String): String {
        fun blk(k: String, v: String) = "$k ${v.toByteArray(StandardCharsets.UTF_8).size}\n$v\n"
        return "ovelhas-custom-1\n" +
            blk("id", "setor-norte") +
            blk("titulo", title) +
            blk("objetivo", "Liste as ovelhas.") +
            blk("seed", "CREATE TABLE t(id int);") +
            blk("solucao", "SELECT id FROM t;") +
            blk("dica", "Use SELECT.") +
            blk("ordem", "0")
    }

    @Test
    fun fullBackupExportAndImportRoundTripPreservesMultipleJourneysAndCustomChallenges() {
        val root = Files.createTempDirectory("ovelhas-backup-test").toFile()
        try {
            val src = File(root, "save_src").apply { mkdirs() }
            File(src, ".ovelhas-save").writeText(validSavePayload("j1"), StandardCharsets.UTF_8)
            File(src, ".ovelhas-save.idioma").writeText("pt\n", StandardCharsets.UTF_8)
            File(src, ".ovelhas-save.lock").writeText("ignored", StandardCharsets.UTF_8)
            val jornadasDir = File(src, ".ovelhas-save.jornadas").apply { mkdirs() }
            File(jornadasDir, "atual").writeText("3\n", StandardCharsets.UTF_8)
            File(jornadasDir, "2.save").writeText(validSavePayload("j2"), StandardCharsets.UTF_8)
            File(jornadasDir, "3.save").writeText(validSavePayload("j3"), StandardCharsets.UTF_8)
            val customDir = File(src, "desafios-custom").apply { mkdirs() }
            File(customDir, "setor-norte.ovdesafio").writeText(
                validChallengePayload("Setor Norte"),
                StandardCharsets.UTF_8,
            )

            assertTrue(JourneyBackup.hasBackupableData(src))
            val zipOut = ByteArrayOutputStream()
            val count = JourneyBackup.exportToZip(src, zipOut)
            assertEquals(6, count)
            val zipBytes = zipOut.toByteArray()
            assertTrue(JourneyBackup.isZipPayload(zipBytes))

            val dst = File(root, "save_dst")
            val imported = JourneyBackup.importFromBytes(dst, zipBytes, strictValidator())
            assertTrue(imported.isFullArchive)
            assertEquals(6, imported.fileCount)
            assertEquals(validSavePayload("j1"), File(dst, ".ovelhas-save").readText())
            assertEquals("pt\n", File(dst, ".ovelhas-save.idioma").readText())
            assertEquals("3\n", File(dst, ".ovelhas-save.jornadas/atual").readText())
            assertEquals(validSavePayload("j2"), File(dst, ".ovelhas-save.jornadas/2.save").readText())
            assertEquals(validSavePayload("j3"), File(dst, ".ovelhas-save.jornadas/3.save").readText())
            assertTrue(File(dst, "desafios-custom/setor-norte.ovdesafio").isFile)
            assertFalse(File(dst, ".ovelhas-save.lock").exists())
        } finally {
            root.deleteRecursively()
        }
    }

    @Test
    fun truncatedSaveWithValidHeaderIsRejectedWithoutTouchingOriginalJourneys() {
        val root = Files.createTempDirectory("ovelhas-truncated-test").toFile()
        try {
            val dst = File(root, "save").apply { mkdirs() }
            File(dst, ".ovelhas-save").writeText(validSavePayload("original"), StandardCharsets.UTF_8)

            // 1. Save legado truncado com cabeçalho aparentemente válido ("ovelhas-14").
            val truncatedSingle = "ovelhas-14\n0 0 0 1 0\n".toByteArray(StandardCharsets.UTF_8)
            var swapCalled = false
            try {
                JourneyBackup.importFromBytes(
                    dst,
                    truncatedSingle,
                    strictValidator(),
                    beforeSwap = { swapCalled = true },
                )
                fail("Save truncado deveria ter sido rejeitado.")
            } catch (_: IllegalArgumentException) {
            }
            assertFalse("beforeSwap não deve rodar quando a validação falha.", swapCalled)
            assertEquals(validSavePayload("original"), File(dst, ".ovelhas-save").readText())

            // 2. ZIP contendo save truncado com cabeçalho aparentemente válido.
            val baos = ByteArrayOutputStream()
            ZipOutputStream(baos).use { zos ->
                zos.putNextEntry(ZipEntry(".ovelhas-save"))
                zos.write(truncatedSingle)
                zos.closeEntry()
            }
            try {
                JourneyBackup.importFromBytes(
                    dst,
                    baos.toByteArray(),
                    strictValidator(),
                    beforeSwap = { swapCalled = true },
                )
                fail("ZIP com save truncado deveria ter sido rejeitado.")
            } catch (_: IllegalArgumentException) {
            }
            assertFalse(swapCalled)
            assertEquals(validSavePayload("original"), File(dst, ".ovelhas-save").readText())
        } finally {
            root.deleteRecursively()
        }
    }

    @Test
    fun failureDuringRestoreRollsBackAndPreservesOriginalData() {
        val root = Files.createTempDirectory("ovelhas-rollback-test").toFile()
        try {
            val src = File(root, "src").apply { mkdirs() }
            File(src, ".ovelhas-save").writeText(validSavePayload("novo"), StandardCharsets.UTF_8)
            val zipOut = ByteArrayOutputStream()
            JourneyBackup.exportToZip(src, zipOut)

            val dst = File(root, "dst").apply { mkdirs() }
            File(dst, ".ovelhas-save").writeText(validSavePayload("original-intacto"), StandardCharsets.UTF_8)

            try {
                JourneyBackup.importFromBytes(
                    dst,
                    zipOut.toByteArray(),
                    strictValidator(),
                    beforeCommitHook = { throw IllegalStateException("Falha simulada de disco durante troca") },
                )
                fail("Falha simulada deveria abortar a restauração.")
            } catch (_: IllegalStateException) {
            }
            assertEquals(
                "Rollback deve restaurar integralmente os dados originais.",
                validSavePayload("original-intacto"),
                File(dst, ".ovelhas-save").readText(),
            )
        } finally {
            root.deleteRecursively()
        }
    }

    @Test
    fun unifiedExportAndImportLimitsAcceptNearLimitAndRejectOverflowWithClearMessage() {
        val root = Files.createTempDirectory("ovelhas-limits-test").toFile()
        try {
            val src = File(root, "src").apply { mkdirs() }
            val pad = "a".repeat(2048)
            File(src, ".ovelhas-save").writeText(validSavePayload(pad), StandardCharsets.UTF_8)

            // Próximo ao limite unificado: exporta e importa com sucesso.
            val capOk = File(src, ".ovelhas-save").length() + 64
            val zipOut = ByteArrayOutputStream()
            JourneyBackup.exportToZip(src, zipOut, maxSingleSaveBytes = capOk, maxTotalUncompressedBytes = capOk)
            val dst = File(root, "dst")
            val imported = JourneyBackup.importFromBytes(
                dst,
                zipOut.toByteArray(),
                strictValidator(),
                maxSingleSaveBytes = capOk,
                maxTotalUncompressedBytes = capOk,
                maxArchiveBytes = capOk,
            )
            assertEquals(1, imported.fileCount)

            // Acima do limite unificado: exportação e importação recusam com mensagem clara.
            val capSmall = 512L
            try {
                JourneyBackup.exportToZip(src, ByteArrayOutputStream(), maxSingleSaveBytes = capSmall)
                fail("Exportação acima do limite deveria falhar.")
            } catch (e: IllegalArgumentException) {
                assertTrue(e.message.orEmpty().contains("limite"))
            }
            try {
                JourneyBackup.importFromBytes(
                    File(root, "dst2"),
                    zipOut.toByteArray(),
                    strictValidator(),
                    maxSingleSaveBytes = capSmall,
                )
                fail("Importação acima do limite deveria falhar.")
            } catch (e: IllegalArgumentException) {
                assertTrue(e.message.orEmpty().contains("limite"))
            }
        } finally {
            root.deleteRecursively()
        }
    }

    @Test(expected = SecurityException::class)
    fun zipSlipEntryIsRejected() {
        val root = Files.createTempDirectory("ovelhas-zipslip-test").toFile()
        try {
            val baos = ByteArrayOutputStream()
            ZipOutputStream(baos).use { zos ->
                zos.putNextEntry(ZipEntry("../evil.txt"))
                zos.write(validSavePayload("evil").toByteArray(StandardCharsets.UTF_8))
                zos.closeEntry()
            }
            JourneyBackup.importFromBytes(File(root, "save"), baos.toByteArray(), strictValidator())
        } finally {
            root.deleteRecursively()
        }
    }

    @Test
    fun multilineSqlPreservesCommentsTransactionsAndDollarQuotes() {
        val sql = "BEGIN;\r\n" +
            "-- comentario de linha\r\n" +
            "CREATE FUNCTION f() RETURNS text LANGUAGE sql AS \$\$\r\n" +
            "SELECT 'linha 1\r\nlinha 2';\r\n" +
            "\$\$;\r\n" +
            "COMMIT;"
        val normalized = JourneyBackup.normalizeTerminalSql(sql)
        assertTrue(normalized.contains("BEGIN;\n-- comentario de linha\n"))
        assertTrue(normalized.contains("\$\$\nSELECT 'linha 1\nlinha 2';\n\$\$;\nCOMMIT;"))
        assertFalse(normalized.contains("\r"))
    }
    @Test
    fun interruptedImportPutsThePreviousJourneyBack() {
        val root = Files.createTempDirectory("ovelhas-interrupted-test").toFile()
        try {
            val saveDir = File(root, "save")
            // O sistema matou o app depois de mover a pasta antiga e antes de a nova entrar.
            val prev = File(root, "save.import.prev").apply { mkdirs() }
            File(prev, ".ovelhas-save").writeText("jornada antiga")
            File(root, "save.import.staging").mkdirs()
            assertTrue(JourneyBackup.recoverInterruptedImport(saveDir))
            assertEquals("jornada antiga", File(saveDir, ".ovelhas-save").readText())
            assertFalse(File(root, "save.import.prev").exists())
            assertFalse(File(root, "save.import.staging").exists())

            // Mesmo caso no save único: o arquivo antigo ficou só como rollback.
            File(saveDir, ".ovelhas-save").renameTo(File(saveDir, ".ovelhas-save.rollback.tmp"))
            assertTrue(JourneyBackup.recoverInterruptedImport(saveDir))
            assertEquals("jornada antiga", File(saveDir, ".ovelhas-save").readText())
            assertFalse(JourneyBackup.recoverInterruptedImport(saveDir))
        } finally {
            root.deleteRecursively()
        }
    }
}
