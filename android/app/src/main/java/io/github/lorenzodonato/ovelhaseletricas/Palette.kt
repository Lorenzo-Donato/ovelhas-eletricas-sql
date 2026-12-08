package io.github.lorenzodonato.ovelhaseletricas

// Paleta do console portátil. Os valores são ARGB opacos, iguais aos de Color.parseColor,
// mas sem depender do Android, para que os catálogos possam ser testados na JVM.

private fun rgb(hex: String): Int = (0xFF shl 24) or hex.removePrefix("#").toInt(16)

internal val COLOR_CHASSIS = rgb("#0B111E")
internal val COLOR_LCD_BG = rgb("#060B12")
internal val COLOR_BEZEL_BORDER = rgb("#2A4163")
internal val COLOR_HINGE = rgb("#111B2E")
internal val COLOR_DECK_BG = rgb("#0E1626")
internal val COLOR_DRAWER_BG = rgb("#0B1322")
internal val COLOR_INPUT_BAR = rgb("#101A2C")
internal val COLOR_CHIP_BG = rgb("#16233A")
internal val COLOR_BORDER = rgb("#263A58")
internal val COLOR_TEXT = rgb("#DCE8F5")
internal val COLOR_TEXT_BRIGHT = rgb("#F8FAFC")
internal val COLOR_MUTED = rgb("#879CB5")
internal val COLOR_PHOSPHOR = rgb("#2EF2A5")
internal val COLOR_AMBER = rgb("#FBBF24")
internal val COLOR_ERROR = rgb("#F87171")
internal val COLOR_SQL_CHIP = rgb("#2EF2A5")
internal val COLOR_CMD_CHIP = rgb("#38BDF8")
internal val COLOR_TABLE_CHIP = rgb("#C084FC")
internal val COLOR_FUNC_CHIP = rgb("#60A5FA")
internal val COLOR_ACTION_CHIP = rgb("#FBBF24")
internal val COLOR_DANGER_CHIP = rgb("#F87171")
