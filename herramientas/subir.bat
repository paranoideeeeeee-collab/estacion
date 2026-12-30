@echo off
rem Sube esta carpeta a tu proyecto de GitLab. No guarda ni pide contrasenas: Git abre tu navegador para entrar.
setlocal
cd /d "%~dp0"
git --version >nul 2>nul
if errorlevel 1 goto singit
rem quita las versiones anteriores de cada plugin
@LIMPIEZA@
if not exist .git git init -q -b main
git config user.name "Firmament"
git config user.email "firmament@localhost"
git remote remove origin >nul 2>nul
git remote add origin @DIRECCION@
rem sigue la historia que ya este en GitLab, aunque esta carpeta sea nueva
git fetch -q origin main >nul 2>nul
if not errorlevel 1 git reset -q --soft FETCH_HEAD
git add -A
git commit -q -m "Plugins y codigo al dia"
echo Subiendo a @DIRECCION@
git push -u origin main
if errorlevel 1 goto mal
echo.
echo LISTO. Ya esta en GitLab.
pause
exit /b 0
:singit
echo Falta Git. Descargalo de https://git-scm.com/download/win , instalalo con todo como viene y vuelve a abrir esto.
pause
exit /b 1
:mal
echo.
echo No se pudo subir. Mandale una captura de esta ventana a Claude.
pause
exit /b 1
