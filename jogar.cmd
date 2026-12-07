@echo off
rem Ovelhas Eletricas no Windows 10 e 11, com dois cliques.
rem - No pacote para Windows (runtime\ com ovelhas.exe e um PostgreSQL portatil), joga sem
rem   instalar nada: o jogo cria um banco temporario so para esta sessao e o apaga ao sair.
rem - Numa copia do codigo (pasta src\), compila a versao atual e joga pelo Docker Compose.
rem   OVE_USAR_PACOTE=1 forca o runtime\ mesmo assim.
rem "call" faz o script voltar mesmo quando docker e um .cmd, e nao um .exe.
setlocal EnableExtensions
cd /d "%~dp0"
if not exist "runtime\ovelhas.exe" goto docker
if not exist "src\" goto nativo
if "%OVE_USAR_PACOTE%"=="1" goto nativo
goto docker

:nativo
rem O ovelhas.exe sobe sozinho um PostgreSQL temporario (runtime\postgresql), guarda o
rem progresso em %LOCALAPPDATA%\OvelhasEletricas e para o servidor ao sair, mesmo se a
rem janela for fechada no X.
"%~dp0runtime\ovelhas.exe" %*
exit /b %errorlevel%

:docker
where docker >nul 2>nul
if errorlevel 1 (
    echo Docker nao encontrado. Baixe o pacote para Windows na pagina de releases ou instale o Docker Desktop.
    echo Docker not found. Download the Windows package from the releases page or install Docker Desktop.
    echo https://github.com/Lorenzo-Donato/ovelhas-eletricas-sql/releases
    pause
    exit /b 1
)
call docker info >nul 2>nul
if errorlevel 1 (
    echo Abra o Docker Desktop e tente de novo.
    echo Start Docker Desktop and try again.
    pause
    exit /b 1
)
call docker compose run --build --rm jogo %*
set codigo=%errorlevel%
call docker compose stop db >nul 2>nul
if not "%codigo%"=="0" pause
exit /b %codigo%
