@echo off
REM Test de recepcio de plaques T-Beam. Doble clic o executa'l des de cmd.
REM Deixa la finestra oberta en acabar (-Pause).

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\recepcio.ps1" -Pause %*

if errorlevel 1 (
    echo.
    echo ATENCIO: alguna prova ha fallat. Revisa la fitxa.
)
