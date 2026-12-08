#!/usr/bin/env python3
"""Aplica patches mínimos e verificáveis no PostgreSQL 17 e na libandroid-shmem para Android."""

from __future__ import annotations

import pathlib
import re
import sys


def substituir_exato(caminho: pathlib.Path, alvo: str, novo: str, descricao: str, contagem: int = 1) -> None:
    texto = caminho.read_text(encoding="utf-8")
    encontradas = texto.count(alvo)
    if encontradas < contagem:
        raise RuntimeError(f"Trecho esperado não encontrado em {caminho} ({descricao}; achou {encontradas}).")
    caminho.write_text(texto.replace(alvo, novo, contagem), encoding="utf-8")


SHM_HELPERS = """
#ifdef __ANDROID__
#include <limits.h>
static const char *
ove_android_tmpdir(void)
{
    const char *dir = getenv("TMPDIR");
    return (dir && dir[0] != '\\0') ? dir : "/tmp";
}

static int
shm_open(const char *name, int oflag, mode_t mode)
{
    const char *tmpdir = ove_android_tmpdir();
    char fname[PATH_MAX];
    int n;

    while (name[0] == '/')
        ++name;
    if (name[0] == '\\0')
    {
        errno = EINVAL;
        return -1;
    }
    n = snprintf(fname, sizeof(fname), "%s/%s", tmpdir, name);
    if (n < 0 || (size_t) n >= sizeof(fname))
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    return open(fname, oflag | O_CLOEXEC, mode);
}

static int
shm_unlink(const char *name)
{
    const char *tmpdir = ove_android_tmpdir();
    char fname[PATH_MAX];
    int n;

    while (name[0] == '/')
        ++name;
    if (name[0] == '\\0')
    {
        errno = EINVAL;
        return -1;
    }
    n = snprintf(fname, sizeof(fname), "%s/%s", tmpdir, name);
    if (n < 0 || (size_t) n >= sizeof(fname))
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    return unlink(fname);
}
#endif
"""


def patch_zic(pg_dir: pathlib.Path) -> None:
    zic = pg_dir / "src/timezone/zic.c"
    texto = zic.read_text(encoding="utf-8")
    if "#undef qsort" not in texto:
        substituir_exato(
            zic,
            '#include "tzfile.h"\n',
            '#include "tzfile.h"\n#undef qsort\n',
            "zic undef qsort",
        )
    texto = zic.read_text(encoding="utf-8")
    if "staysymlink = true;" not in texto:
        substituir_exato(
            zic,
            "\tif (staysymlink)\n\t\tstaysymlink = itssymlink(linkname);\n",
            "\tstaysymlink = true;\n",
            "zic always symlink",
        )


def patch_postgres(pg_dir: pathlib.Path) -> None:
    # 1. dsm_impl.c: shm_open / shm_unlink usando TMPDIR no Android.
    dsm = pg_dir / "src/backend/storage/ipc/dsm_impl.c"
    if "ove_android_tmpdir" not in dsm.read_text(encoding="utf-8"):
        substituir_exato(
            dsm,
            '#include "utils/memutils.h"\n',
            '#include "utils/memutils.h"\n' + SHM_HELPERS + "\n",
            "dsm_impl shm helpers",
        )

    # 2. initdb.c: shm helpers, choose_dsm_implementation -> mmap, libpostgres.so.
    initdb = pg_dir / "src/bin/initdb/initdb.c"
    if "ove_android_tmpdir" not in initdb.read_text(encoding="utf-8"):
        substituir_exato(
            initdb,
            '#include "miscadmin.h"\n',
            '#include "miscadmin.h"\n' + SHM_HELPERS + "\n",
            "initdb shm helpers",
        )
    substituir_exato(
        initdb,
        "static const char *\nchoose_dsm_implementation(void)\n{\n",
        "static const char *\nchoose_dsm_implementation(void)\n{\n#ifdef __ANDROID__\n\treturn \"mmap\";\n#endif\n",
        "initdb mmap dsm",
    )
    substituir_exato(
        initdb,
        'find_other_exec(argv0, "postgres", PG_BACKEND_VERSIONSTR,',
        'find_other_exec(argv0, "libpostgres.so", PG_BACKEND_VERSIONSTR,',
        "initdb find libpostgres.so",
    )

    # 3. pg_ctl.c: libpostgres.so, libinitdb.so e /system/bin/sh.
    pg_ctl = pg_dir / "src/bin/pg_ctl/pg_ctl.c"
    substituir_exato(
        pg_ctl,
        'find_other_exec_or_die(argv0, "initdb",',
        'find_other_exec_or_die(argv0, "libinitdb.so",',
        "pg_ctl find libinitdb.so",
    )
    substituir_exato(
        pg_ctl,
        'find_other_exec_or_die(argv0, "postgres", PG_BACKEND_VERSIONSTR)',
        'find_other_exec_or_die(argv0, "libpostgres.so", PG_BACKEND_VERSIONSTR)',
        "pg_ctl find_other_exec_or_die libpostgres.so",
        contagem=2,
    )
    substituir_exato(
        pg_ctl,
        'find_other_exec(argv0, "postgres", PG_BACKEND_VERSIONSTR,',
        'find_other_exec(argv0, "libpostgres.so", PG_BACKEND_VERSIONSTR,',
        "pg_ctl find_other_exec libpostgres.so",
    )
    texto_pg_ctl = pg_ctl.read_text(encoding="utf-8")
    if '"/bin/sh"' in texto_pg_ctl:
        pg_ctl.write_text(texto_pg_ctl.replace('"/bin/sh"', '"/system/bin/sh"'), encoding="utf-8")

    # 4. psql/command.c: /system/bin/sh se houver referência a /bin/sh.
    psql_cmd = pg_dir / "src/bin/psql/command.c"
    texto_psql = psql_cmd.read_text(encoding="utf-8")
    if '"/bin/sh"' in texto_psql:
        psql_cmd.write_text(texto_psql.replace('"/bin/sh"', '"/system/bin/sh"'), encoding="utf-8")

    # 5. collationcmds.c: desabilita `locale -a` no Android.
    collation = pg_dir / "src/backend/commands/collationcmds.c"
    substituir_exato(
        collation,
        "#if !defined(WIN32)\n#define READ_LOCALE_A_OUTPUT\n#endif",
        "#if !defined(WIN32) && !defined(__ANDROID__)\n#define READ_LOCALE_A_OUTPUT\n#endif",
        "collationcmds disable locale -a",
    )

    # 6. path.c: permite relocar share/ e pkglib/ por OVE_PG_SHARE e OVE_PG_LIB.
    path_c = pg_dir / "src/port/path.c"
    substituir_exato(
        path_c,
        "void\nget_share_path(const char *my_exec_path, char *ret_path)\n{\n",
        (
            "void\nget_share_path(const char *my_exec_path, char *ret_path)\n{\n"
            "#ifdef __ANDROID__\n"
            "\t{\n"
            "\t\tconst char *env_share = getenv(\"OVE_PG_SHARE\");\n"
            "\t\tif (env_share && env_share[0] != '\\0')\n"
            "\t\t{\n"
            "\t\t\tstrlcpy(ret_path, env_share, MAXPGPATH);\n"
            "\t\t\tcanonicalize_path(ret_path);\n"
            "\t\t\treturn;\n"
            "\t\t}\n"
            "\t}\n"
            "#endif\n"
        ),
        "path.c OVE_PG_SHARE",
    )
    substituir_exato(
        path_c,
        "void\nget_pkglib_path(const char *my_exec_path, char *ret_path)\n{\n",
        (
            "void\nget_pkglib_path(const char *my_exec_path, char *ret_path)\n{\n"
            "#ifdef __ANDROID__\n"
            "\t{\n"
            "\t\tconst char *env_lib = getenv(\"OVE_PG_LIB\");\n"
            "\t\tif (env_lib && env_lib[0] != '\\0')\n"
            "\t\t{\n"
            "\t\t\tstrlcpy(ret_path, env_lib, MAXPGPATH);\n"
            "\t\t\tcanonicalize_path(ret_path);\n"
            "\t\t\treturn;\n"
            "\t\t}\n"
            "\t}\n"
            "#endif\n"
        ),
        "path.c OVE_PG_LIB",
    )

    # 7. dfmgr.c: no Android, módulos em nativeLibraryDir têm prefixo lib (ex.: libplpgsql.so).
    dfmgr = pg_dir / "src/backend/utils/fmgr/dfmgr.c"
    helper_dfmgr = """
#ifdef __ANDROID__
static char *
ove_android_lib_fallback(const char *name, bool have_slash)
{
    const char *slash;
    const char *base;
    char *prefixed;
    char *with_ext;
    char *full;

    slash = strrchr(name, '/');
    base = slash ? slash + 1 : name;
    if (strncmp(base, "lib", 3) == 0)
        return NULL;

    if (slash)
        prefixed = psprintf("%.*s/lib%s", (int) (slash - name), name, base);
    else
        prefixed = psprintf("lib%s", base);

    if (!have_slash)
    {
        full = find_in_dynamic_libpath(prefixed);
        if (full)
        {
            pfree(prefixed);
            return full;
        }
        with_ext = psprintf("%s%s", prefixed, DLSUFFIX);
        pfree(prefixed);
        full = find_in_dynamic_libpath(with_ext);
        pfree(with_ext);
        return full;
    }

    full = substitute_libpath_macro(prefixed);
    if (pg_file_exists(full))
    {
        pfree(prefixed);
        return full;
    }
    pfree(full);

    with_ext = psprintf("%s%s", prefixed, DLSUFFIX);
    pfree(prefixed);
    full = substitute_libpath_macro(with_ext);
    pfree(with_ext);
    if (pg_file_exists(full))
        return full;
    pfree(full);
    return NULL;
}
#endif

"""
    substituir_exato(
        dfmgr,
        "static char *\nexpand_dynamic_library_name(const char *name)\n{",
        helper_dfmgr + "static char *\nexpand_dynamic_library_name(const char *name)\n{",
        "dfmgr android helper",
    )
    substituir_exato(
        dfmgr,
        "\t/*\n\t * If we can't find the file, just return the string as-is.",
        (
            "#ifdef __ANDROID__\n"
            "\tfull = ove_android_lib_fallback(name, have_slash);\n"
            "\tif (full)\n"
            "\t\treturn full;\n"
            "#endif\n\n"
            "\t/*\n\t * If we can't find the file, just return the string as-is."
        ),
        "dfmgr android fallback",
    )

    # 8. src/backend/Makefile: vincula libandroid-shmem e liblog.
    backend_mk = pg_dir / "src/backend/Makefile"
    if "-landroid-shmem" not in backend_mk.read_text(encoding="utf-8"):
        substituir_exato(
            backend_mk,
            "override LDFLAGS := $(LDFLAGS) $(LDFLAGS_EX) $(LDFLAGS_EX_BE)\n",
            "override LDFLAGS := $(LDFLAGS) $(LDFLAGS_EX) $(LDFLAGS_EX_BE)\nLIBS += -landroid-shmem -llog\n",
            "backend Makefile link libandroid-shmem",
        )


def patch_libandroid_shmem(shmem_dir: pathlib.Path) -> None:
    shmem_c = shmem_dir / "shmem.c"

    # 1. Usa TMPDIR do app em vez de _PATH_TMP (/data/local/tmp, sem permissão).
    substituir_exato(
        shmem_c,
        '#define ASHV_KEY_SYMLINK_PATH _PATH_TMP "ashv_key_%d"\n#define ANDROID_SHMEM_SOCKNAME "/dev/shm/%08x"\n',
        (
            'static const char *ashv_tmpdir(void) {\n'
            '\tconst char *dir = getenv("TMPDIR");\n'
            '\treturn (dir && dir[0] != \'\\0\') ? dir : "/tmp";\n'
            '}\n'
            '#define ANDROID_SHMEM_SOCKNAME "/ovelhas-shm-%u-%08x"\n'
        ),
        "shmem tmpdir and uid-scoped socket name",
    )

    # 2. Inclui getuid() nos nomes de socket abstrato para isolar por UID.
    texto = shmem_c.read_text(encoding="utf-8")
    texto, n_sock = re.subn(
        r'sprintf\(&addr\.sun_path\[1\],\s*ANDROID_SHMEM_SOCKNAME,\s*([^;]+)\);',
        r'snprintf(&addr.sun_path[1], sizeof(addr.sun_path) - 1, ANDROID_SHMEM_SOCKNAME, (unsigned)getuid(), \1);',
        texto,
    )
    if n_sock < 2:
        raise RuntimeError(f"Esperava ao menos 2 chamadas ANDROID_SHMEM_SOCKNAME em shmem.c, achou {n_sock}")
    texto, n_buf = re.subn(
        r'sprintf\(buf,\s*ANDROID_SHMEM_SOCKNAME\s*"-%d",\s*ashv_local_socket_id,\s*idx\);',
        'snprintf(buf, sizeof(buf), ANDROID_SHMEM_SOCKNAME "-%d", (unsigned)getuid(), ashv_local_socket_id, idx);',
        texto,
    )
    if n_buf != 1:
        raise RuntimeError(f"Esperava 1 chamada sprintf(buf, ANDROID_SHMEM_SOCKNAME ...) em shmem.c, achou {n_buf}")
    if 'sprintf(symlink_path, ASHV_KEY_SYMLINK_PATH, key);' not in texto:
        raise RuntimeError("ASHV_KEY_SYMLINK_PATH não encontrado em shmem.c")
    texto = texto.replace(
        'sprintf(symlink_path, ASHV_KEY_SYMLINK_PATH, key);',
        'snprintf(symlink_path, sizeof(symlink_path), "%s/ashv_key_%d", ashv_tmpdir(), key);',
    )

    # 3. Evita loop infinito se symlink falhar por erro diferente de EEXIST.
    alvo_symlink = 'if (symlink(num_buffer, symlink_path) == 0) break;'
    if alvo_symlink not in texto:
        raise RuntimeError("chamada symlink() não encontrada em shmem.c")
    texto = texto.replace(
        alvo_symlink,
        'if (symlink(num_buffer, symlink_path) == 0) break;\n\t\t\tif (errno != EEXIST) { pthread_mutex_unlock(&mutex); return -1; }',
    )

    # 4. Verifica SO_PEERCRED na thread do socket para rejeitar qualquer outro UID.
    alvo_accept = 'while ((sendsock = accept(sock, (struct sockaddr *)&addr, &len)) != -1) {'
    if alvo_accept not in texto:
        raise RuntimeError("loop accept() não encontrado em shmem.c")
    texto = texto.replace(
        alvo_accept,
        (
            alvo_accept
            + '\n\t\tstruct ucred peer_cred;\n'
            + '\t\tsocklen_t peer_len = sizeof(peer_cred);\n'
            + '\t\tif (getsockopt(sendsock, SOL_SOCKET, SO_PEERCRED, &peer_cred, &peer_len) != 0'
            + ' || peer_cred.uid != geteuid()) {\n'
            + '\t\t\tclose(sendsock);\n'
            + '\t\t\tcontinue;\n'
            + '\t\t}'
        ),
        1,
    )
    shmem_c.write_text(texto, encoding="utf-8")


def main() -> None:
    if len(sys.argv) != 3 or sys.argv[1] not in {"zic", "postgres", "shmem"}:
        sys.exit("Uso: aplicar_patches.py <zic|postgres|shmem> <pasta>")
    modo = sys.argv[1]
    pasta = pathlib.Path(sys.argv[2])
    if modo == "zic":
        patch_zic(pasta)
    elif modo == "postgres":
        patch_postgres(pasta)
    else:
        patch_libandroid_shmem(pasta)


if __name__ == "__main__":
    main()
