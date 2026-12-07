@echo off
rem Ovelhas Eletricas no Windows 10 e 11, com dois cliques.
rem - No pacote para Windows (runtime\ com ovelhas.exe e um PostgreSQL portatil), joga sem
rem   instalar nada: cria um banco temporario so para esta sessao e o apaga ao sair.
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
set "PGBIN=%~dp0runtime\postgresql\bin"
set /a PORTA=20000 + %RANDOM% %% 20000
set "PASTA=%TEMP%\ovelhas-%RANDOM%%RANDOM%"
mkdir "%PASTA%" || goto falhou
"%PGBIN%\initdb.exe" -D "%PASTA%\dados" -U postgres --no-locale --encoding=UTF8 --auth=trust > "%PASTA%\init.log" 2>&1 || (type "%PASTA%\init.log" & goto limpar)
>> "%PASTA%\dados\postgresql.conf" echo listen_addresses = '127.0.0.1'
>> "%PASTA%\dados\postgresql.conf" echo port = %PORTA%
"%PGBIN%\pg_ctl.exe" -D "%PASTA%\dados" -l "%PASTA%\servidor.log" -w start > nul || (type "%PASTA%\servidor.log" & goto limpar)
"%PGBIN%\psql.exe" -X -q -h 127.0.0.1 -p %PORTA% -U postgres -d postgres -f "%~dp0bootstrap.sql" > "%PASTA%\bootstrap.log" 2>&1 || (type "%PASTA%\bootstrap.log" & goto parar)
set "OVE_DB=host=127.0.0.1 port=%PORTA% dbname=sonhos_sql user=pastor"
if not defined OVE_SAVE set "OVE_SAVE=%~dp0.ovelhas-save"
"%~dp0runtime\ovelhas.exe" %*
set codigo=%errorlevel%
"%PGBIN%\pg_ctl.exe" -D "%PASTA%\dados" -m fast -w stop > nul 2>&1
rmdir /s /q "%PASTA%" 2> nul
if not "%codigo%"=="0" pause
exit /b %codigo%

:parar
"%PGBIN%\pg_ctl.exe" -D "%PASTA%\dados" -m fast -w stop > nul 2>&1
:limpar
rmdir /s /q "%PASTA%" 2> nul
:falhou
echo Nao foi possivel preparar o banco local.
echo Could not prepare the local database.
pause
exit /b 1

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
