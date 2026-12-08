#include <jni.h>

#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include <vector>

namespace {
std::vector<std::string> copyStringArray(JNIEnv* env, jobjectArray arr) {
    std::vector<std::string> out;
    if (!arr) {
        return out;
    }
    const jsize len = env->GetArrayLength(arr);
    out.reserve(static_cast<std::size_t>(len));
    for (jsize i = 0; i < len; ++i) {
        auto* jstr = static_cast<jstring>(env->GetObjectArrayElement(arr, i));
        if (!jstr) {
            continue;
        }
        const char* chars = env->GetStringUTFChars(jstr, nullptr);
        if (chars) {
            out.emplace_back(chars);
            env->ReleaseStringUTFChars(jstr, chars);
        }
        env->DeleteLocalRef(jstr);
    }
    return out;
}
}

extern "C" {

JNIEXPORT jintArray JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeSpawnPty(
    JNIEnv* env,
    jclass,
    jstring jExecPath,
    jobjectArray jArgv,
    jobjectArray jEnvp,
    jstring jWorkDir,
    jint cols,
    jint rows) {
    const char* execPathRaw = env->GetStringUTFChars(jExecPath, nullptr);
    const std::string execPath = execPathRaw ? execPathRaw : "";
    if (execPathRaw) {
        env->ReleaseStringUTFChars(jExecPath, execPathRaw);
    }
    const char* workDirRaw = jWorkDir ? env->GetStringUTFChars(jWorkDir, nullptr) : nullptr;
    const std::string workDir = workDirRaw ? workDirRaw : "";
    if (workDirRaw) {
        env->ReleaseStringUTFChars(jWorkDir, workDirRaw);
    }

    auto argvStrings = copyStringArray(env, jArgv);
    auto envpStrings = copyStringArray(env, jEnvp);

    int masterFd = posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (masterFd < 0) {
        return nullptr;
    }
    if (grantpt(masterFd) != 0 || unlockpt(masterFd) != 0) {
        close(masterFd);
        return nullptr;
    }
    char slaveName[128] = {};
    if (ptsname_r(masterFd, slaveName, sizeof(slaveName)) != 0) {
        close(masterFd);
        return nullptr;
    }

    struct winsize ws{};
    ws.ws_col = static_cast<unsigned short>(cols > 20 ? cols : 72);
    ws.ws_row = static_cast<unsigned short>(rows > 10 ? rows : 32);
    ioctl(masterFd, TIOCSWINSZ, &ws);

    std::vector<char*> argvPtrs;
    argvPtrs.reserve(argvStrings.size() + 1);
    for (auto& s : argvStrings) {
        argvPtrs.push_back(s.data());
    }
    argvPtrs.push_back(nullptr);

    std::vector<char*> envpPtrs;
    envpPtrs.reserve(envpStrings.size() + 1);
    for (auto& s : envpStrings) {
        envpPtrs.push_back(s.data());
    }
    envpPtrs.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) {
        close(masterFd);
        return nullptr;
    }

    if (pid == 0) {
        // Processo filho: abre o lado escravo do PTY como terminal controlador.
        setsid();
        const int slaveFd = open(slaveName, O_RDWR);
        if (slaveFd < 0) {
            _exit(126);
        }
        ioctl(slaveFd, TIOCSCTTY, 0);
        ioctl(slaveFd, TIOCSWINSZ, &ws);

        struct termios tio{};
        if (tcgetattr(slaveFd, &tio) == 0) {
            // Modo canônico UTF-8 com eco e ISIG (Ctrl-C gera SIGINT ao processo).
            tio.c_lflag |= (ICANON | ECHO | ISIG);
            tio.c_oflag |= (OPOST | ONLCR);
            tio.c_iflag |= (ICRNL | IUTF8);
            tcsetattr(slaveFd, TCSANOW, &tio);
        }

        dup2(slaveFd, STDIN_FILENO);
        dup2(slaveFd, STDOUT_FILENO);
        dup2(slaveFd, STDERR_FILENO);
        if (slaveFd > STDERR_FILENO) {
            close(slaveFd);
        }
        close(masterFd);

        if (!workDir.empty()) {
            (void)chdir(workDir.c_str());
        }

        execve(execPath.c_str(), argvPtrs.data(), envpPtrs.data());
        _exit(127);
    }

    jintArray result = env->NewIntArray(2);
    if (!result) {
        close(masterFd);
        kill(-pid, SIGKILL);
        return nullptr;
    }
    jint pair[2] = {masterFd, static_cast<jint>(pid)};
    env->SetIntArrayRegion(result, 0, 2, pair);
    return result;
}

JNIEXPORT jint JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeRead(
    JNIEnv* env,
    jclass,
    jint fd,
    jbyteArray jBuf) {
    if (fd < 0 || !jBuf) {
        return -1;
    }
    const jsize cap = env->GetArrayLength(jBuf);
    if (cap <= 0) {
        return 0;
    }
    struct pollfd pfd{};
    pfd.fd = fd;
    pfd.events = POLLIN;
    int prc = 0;
    do {
        prc = poll(&pfd, 1, 250);
    } while (prc < 0 && errno == EINTR);
    if (prc == 0) {
        return -2;
    }
    if (prc < 0) {
        return -1;
    }
    std::vector<jbyte> tmp(static_cast<std::size_t>(cap));
    ssize_t n = -1;
    do {
        n = read(fd, tmp.data(), static_cast<std::size_t>(cap));
    } while (n < 0 && errno == EINTR);
    if (n > 0) {
        env->SetByteArrayRegion(jBuf, 0, static_cast<jsize>(n), tmp.data());
    }
    return static_cast<jint>(n);
}

JNIEXPORT jint JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeWrite(
    JNIEnv* env,
    jclass,
    jint fd,
    jbyteArray jData) {
    if (fd < 0 || !jData) {
        return -1;
    }
    const jsize len = env->GetArrayLength(jData);
    if (len <= 0) {
        return 0;
    }
    jbyte* raw = env->GetByteArrayElements(jData, nullptr);
    if (!raw) {
        return -1;
    }
    jsize total = 0;
    while (total < len) {
        const ssize_t n = write(fd, raw + total, static_cast<std::size_t>(len - total));
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            total = -1;
            break;
        }
        total += static_cast<jsize>(n);
    }
    env->ReleaseByteArrayElements(jData, raw, JNI_ABORT);
    return total;
}

JNIEXPORT void JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeResize(
    JNIEnv*,
    jclass,
    jint fd,
    jint pid,
    jint cols,
    jint rows) {
    if (fd < 0) {
        return;
    }
    struct winsize ws{};
    ws.ws_col = static_cast<unsigned short>(cols > 20 ? cols : 72);
    ws.ws_row = static_cast<unsigned short>(rows > 10 ? rows : 32);
    ioctl(fd, TIOCSWINSZ, &ws);
    if (pid > 0) {
        kill(-pid, SIGWINCH);
    }
}

JNIEXPORT void JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeSignalGroup(
    JNIEnv*,
    jclass,
    jint pid,
    jint sig) {
    if (pid > 0) {
        kill(-pid, sig);
    }
}

JNIEXPORT void JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeSignalPid(
    JNIEnv*,
    jclass,
    jint pid,
    jint sig) {
    if (pid > 0) {
        kill(pid, sig);
    }
}

JNIEXPORT jint JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeWaitPid(
    JNIEnv*,
    jclass,
    jint pid) {
    if (pid <= 0) {
        return -1;
    }
    int status = 0;
    pid_t r = 0;
    do {
        r = waitpid(pid, &status, 0);
    } while (r < 0 && errno == EINTR);
    if (r != pid) {
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }
    return 0;
}

JNIEXPORT void JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeCloseFd(
    JNIEnv*,
    jclass,
    jint fd) {
    if (fd >= 0) {
        close(fd);
    }
}

JNIEXPORT jboolean JNICALL
Java_io_github_lorenzodonato_ovelhaseletricas_PtyBridge_nativeChmod(
    JNIEnv* env,
    jclass,
    jstring jPath,
    jint mode) {
    if (!jPath) {
        return JNI_FALSE;
    }
    const char* path = env->GetStringUTFChars(jPath, nullptr);
    if (!path) {
        return JNI_FALSE;
    }
    const int rc = chmod(path, static_cast<mode_t>(mode));
    env->ReleaseStringUTFChars(jPath, path);
    return rc == 0 ? JNI_TRUE : JNI_FALSE;
}

} // extern "C"
