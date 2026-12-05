#include "motor/arquivo.hpp"
#include "i18n/idioma.hpp"

#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

TravaDeArquivo::TravaDeArquivo(std::filesystem::path arquivo) {
    arquivo += ".lock";
#ifdef _WIN32
    trava_ = CreateFileW(arquivo.c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                         nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (trava_ != INVALID_HANDLE_VALUE) {
        return;
    }
#else
    trava_ = open(arquivo.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (trava_ >= 0) {
        if (flock(trava_, LOCK_EX | LOCK_NB) == 0) {
            return;
        }
        close(trava_);
    }
#endif
    throw std::runtime_error(mensagem("O progresso está em uso ou a pasta não permite gravação. Feche a outra sessão ou escolha outro arquivo com OVE_SAVE.", "The save is in use or its directory is read-only. Close the other session or choose another path with OVE_SAVE."));
}

TravaDeArquivo::~TravaDeArquivo() {
#ifdef _WIN32
    CloseHandle(trava_);
#else
    close(trava_);
#endif
}
