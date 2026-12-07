# 0014. Pacotes prontos para Windows e Linux, publicados por tag

- **Status:** aceito
- **Data:** 2026-12-07

## Contexto

Para jogar era preciso compilar o jogo e instalar o PostgreSQL, ou usar Docker. No Windows, o `jogar.sh` não roda, e o `jogar.cmd` dependia do Docker. A entrada do terminal usava a libedit, que não existe no Windows.

## Decisão

- No Windows, `src/terminal/entrada_windows.cpp` substitui a libedit. O próprio console edita a linha e guarda o histórico, a leitura usa `ReadConsoleW` para que os acentos cheguem em UTF-8, e as sequências ANSI são ligadas no console. O CMake escolhe a implementação pela plataforma, e a versão POSIX continua igual.
- O workflow `release.yml` monta dois pacotes, cada um com o jogo e um PostgreSQL próprio:
  - Windows x64: o jogo é compilado no MSYS2 UCRT64 com a libpq de lá, e o servidor é o PostgreSQL oficial para Windows (da EDB, compilado com MSVC), que já vem na imagem do runner. O postgres do MSYS2 foi descartado porque o processo do backend caía (exceção 0xC0000028) ao receber `SELECT 1; SELECT 2;` pelo protocolo estendido;
  - Linux x86-64: imagem manylinux_2_28 (glibc 2.28), com o PostgreSQL 17 compilado do código-fonte.
- Antes de publicar, o workflow roda a suíte completa no Windows contra um PostgreSQL local e abre cada pacote pelo próprio launcher.
- Uma tag `v*` publica a release. Pull requests que mexem no empacotamento só montam e testam.
- O `jogar.cmd` usa o `runtime\` do pacote quando a pasta não tem `src\`, e o Docker numa cópia do código. Ele cria um banco temporário em `127.0.0.1`, numa porta aleatória, e o apaga ao sair.

## Alternativas consideradas

- **Só Docker no Windows:** exige instalar e abrir o Docker Desktop, o que é demais para quem só quer jogar.
- **Compilar o jogo com MSVC:** exigiria outro caminho para a entrada do terminal e para a libpq. Só o servidor precisa ser o oficial, e o cliente do MSYS2 conversa com ele pelo protocolo normal.
- **Usar o servidor do MSYS2:** foi a primeira tentativa, e a suíte derrubou o backend no CI.
- **Uma porta de libedit para Windows (wineditline):** traria mais uma dependência para recuperar o Tab e o modo vi. O histórico do console já cobre o essencial.

## Consequências

- No Windows não há autocompletar com Tab nem modo vi, e o editor externo (`/editar`) indica o `/editor`.
- Código que use APIs POSIX precisa de um caminho `_WIN32` ou de um arquivo próprio. O build do Windows no CI acusa o esquecimento.
