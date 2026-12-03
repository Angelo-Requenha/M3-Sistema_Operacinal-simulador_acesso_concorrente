@echo off
setlocal EnableExtensions EnableDelayedExpansion
rem (o proprio programa coloca o console em UTF-8; chcp 65001 aqui quebraria o vcvars do Visual Studio)
cd /d "%~dp0"

rem Uso: compilar_e_executar.bat                -> abre o menu
rem      compilar_e_executar.bat --situacao a   -> roda direto (a, b ou ambas)
rem      outras opcoes: [valorInicial] [incP1] [incP2] --passo --ordem 1212 --sem-cor

set "SAIDA=build\simulador.exe"
if not exist build mkdir build

rem ---- 1) g++ (MinGW / MSYS2) no PATH ou em C:\mingw64 ----
where g++ >nul 2>nul
if !errorlevel! equ 0 goto compilar_gpp
if exist "C:\mingw64\bin\g++.exe" (
    set "PATH=C:\mingw64\bin;!PATH!"
    goto compilar_gpp
)

rem ---- 2) cl (MSVC) ja configurado no PATH ----
where cl >nul 2>nul
if !errorlevel! equ 0 goto compilar_msvc

rem ---- 3) procura o Visual Studio instalado ----
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "!VSWHERE!" goto sem_compilador
set "VSDIR="
for /f "usebackq tokens=*" %%i in (`"!VSWHERE!" -latest -products * -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto sem_compilador
if not exist "!VSDIR!\VC\Auxiliary\Build\vcvarsall.bat" goto sem_compilador
echo [build] Configurando o ambiente do Visual Studio...
call "!VSDIR!\VC\Auxiliary\Build\vcvars64.bat" >nul
goto compilar_msvc

:compilar_gpp
echo [build] Compilando com g++...
set "FONTES=main.cpp"
for %%f in (src\*.cpp) do set "FONTES=!FONTES! %%f"
g++ -std=c++17 -Wall -Wextra -O2 -static !FONTES! -o "%SAIDA%"
if errorlevel 1 goto erro_compilacao
goto executar

:compilar_msvc
echo [build] Compilando com MSVC (cl)...
cl /nologo /std:c++17 /EHsc /W4 /utf-8 /O2 main.cpp src\*.cpp /Fobuild\ /Fe"%SAIDA%"
if errorlevel 1 goto erro_compilacao
goto executar

:executar
"%SAIDA%" %*
goto fim

:sem_compilador
echo [erro] Nenhum compilador C++ encontrado.
echo        Instale o MinGW-w64 (g++) ou o Visual Studio com "Desenvolvimento para desktop com C++".
goto pausar_se_duplo_clique

:erro_compilacao
echo [erro] Falha na compilacao.
goto pausar_se_duplo_clique

:pausar_se_duplo_clique
rem Mantem a janela aberta para ler o erro quando o .bat e aberto com duplo clique.
echo !cmdcmdline! | findstr /i /c:"%~nx0" >nul && pause

:fim
endlocal
