@echo off
rem Ovelhas Eletricas no Windows: compila o codigo atual e joga pelo Docker Compose.
rem Dois cliques bastam. Requer o Docker Desktop aberto (ou um docker.cmd que repasse ao WSL).
rem "call" faz o script voltar mesmo quando docker e um .cmd, e nao um .exe.
setlocal
cd /d "%~dp0"
where docker >nul 2>nul
if errorlevel 1 (
    echo Docker nao encontrado. Instale o Docker Desktop: https://www.docker.com/products/docker-desktop/
    echo Docker not found. Install Docker Desktop: https://www.docker.com/products/docker-desktop/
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
