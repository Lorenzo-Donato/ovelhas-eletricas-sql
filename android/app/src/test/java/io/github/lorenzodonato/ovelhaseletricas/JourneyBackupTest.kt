package io.github.lorenzodonato.ovelhaseletricas

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayOutputStream
import java.io.File
import java.nio.charset.StandardCharsets
import java.nio.file.Files
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

class JourneyBackupTest {
    @Test
    fun fullBackupExportAndImportRoundTripPreservesAllJourneysAndCustomChallenges() {
        val root = Files.createTempDirectory("ovelhas-backup-test").toFile()
        try {
            val src = File(root, "save_src").apply { mkdirs() }
            File(src, ".ovelhas-save").writeText("ovelhas-14\n0 0 0 1 0\n", StandardCharsets.UTF_8)
            File(src, ".ovelhas-save.idioma").writeText("pt\n", StandardCharsets.UTF_8)
            File(src, ".ovelhas-save.lock").writeText("ignored", StandardCharsets.UTF_8)
            val jornadasDir = File(src, ".ovelhas-save.jornadas").apply { mkdirs() }
            File(jornadasDir, "atual").writeText("2\n", StandardCharsets.UTF_8)
            File(jornadasDir, "2.save").writeText("ovelhas-14\n1 0 0 1 0\n", StandardCharsets.UTF_8)
            val customDir = File(src, "desafios-custom").apply { mkdirs() }
            File(customDir, "setor-norte.ovdesafio").writeText(
                "ovelhas-custom-1\ntitulo=Setor Norte\n",
                StandardCharsets.UTF_8,
            )

            assertTrue(JourneyBackup.hasBackupableData(src))
            val zipOut = ByteArrayOutputStream()
            val count = JourneyBackup.exportToZip(src, zipOut)
            assertEquals(5, count)
            val zipBytes = zipOut.toByteArray()
            assertTrue(JourneyBackup.isZipPayload(zipBytes))

            val dst = File(root, "save_dst")
            val imported = JourneyBackup.importFromBytes(dst, zipBytes)
            assertTrue(imported.isFullArchive)
            assertEquals(5, imported.fileCount)
            assertEquals("ovelhas-14\n0 0 0 1 0\n", File(dst, ".ovelhas-save").readText())
            assertEquals("pt\n", File(dst, ".ovelhas-save.idioma").readText())
            assertEquals("2\n", File(dst, ".ovelhas-save.jornadas/atual").readText())
            assertEquals("ovelhas-14\n1 0 0 1 0\n", File(dst, ".ovelhas-save.jornadas/2.save").readText())
            assertTrue(File(dst, "desafios-custom/setor-norte.ovdesafio").isFile)
            assertFalse(File(dst, ".ovelhas-save.lock").exists())
        } finally {
            root.deleteRecursively()
        }
    }

    @Test
    fun legacyPlainTextSaveStillImportsCleanly() {
        val root = Files.createTempDirectory("ovelhas-legacy-test").toFile()
        try {
            val dst = File(root, "save")
            val raw = "ovelhas-13\n0 0 0 1 0\n".toByteArray(StandardCharsets.UTF_8)
            val result = JourneyBackup.importFromBytes(dst, raw)
            assertFalse(result.isFullArchive)
            assertEquals(1, result.fileCount)
            assertEquals("ovelhas-13\n0 0 0 1 0\n", File(dst, ".ovelhas-save").readText())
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
                zos.write("ovelhas-14\n".toByteArray(StandardCharsets.UTF_8))
                zos.closeEntry()
            }
            JourneyBackup.importFromBytes(File(root, "save"), baos.toByteArray())
        } finally {
            root.deleteRecursively()
        }
    }

    @Test
    fun multilineSqlPreservesDollarQuotesAndLineComments() {
        val sql = "CREATE FUNCTION f() RETURNS text LANGUAGE sql AS \$\$\r\n" +
            "-- comentario\r\n" +
            "SELECT 'linha 1\r\nlinha 2';\r\n" +
            "\$\$;"
        val normalized = JourneyBackup.normalizeTerminalSql(sql)
        assertTrue(normalized.contains("\$\$\n-- comentario\nSELECT 'linha 1\nlinha 2';\n\$\$;"))
        assertFalse(normalized.contains("\r"))
    }
}
