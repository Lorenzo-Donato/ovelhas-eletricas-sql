#pragma once

#include <cstddef>
#include <chrono>

constexpr std::size_t limiteSql = 65536;
constexpr std::size_t limiteLinhasResultado = 25000;
constexpr std::size_t limiteBytesResultado = 4 * 1024 * 1024;
constexpr std::size_t limiteBytesDiagnostico = 4 * 1024;
constexpr std::size_t limiteAvisosPorEnvio = 32;
constexpr std::size_t limiteObjetosBancada = 64;
constexpr std::size_t limiteArmazenamentoBancada = 64 * 1024 * 1024;
constexpr auto prazoEnvioSql = std::chrono::seconds(12);
