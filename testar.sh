#!/bin/bash
# Instala o .deb, abre o programa em uma tela de mentira, usa e fotografa em testes/fotos.
# Feito para o computador do GitHub (.github/workflows/linux.yml): instala e desinstala o pacote.
set -euo pipefail
cd "$(dirname "$0")"
sudo apt-get install -yq ./instalador/saida/DropGoblin-Linux.deb
desktop-file-validate /usr/share/applications/io.github.bnickbr.DropGoblin.desktop
appstreamcli validate --no-net /usr/share/metainfo/io.github.bnickbr.DropGoblin.metainfo.xml || true
# O programa tem que usar as letras que vão com ele, e não as deste computador.
sudo apt-get remove -yq fonts-texgyre
mkdir -p testes/fotos
export HOME=$(mktemp -d) LANG=pt_BR.UTF-8 XDG_CURRENT_DESKTOP=XFCE NO_AT_BRIDGE=0
unset XDG_CONFIG_HOME XDG_DATA_HOME
resultado=0
xvfb-run -a -s "-screen 0 1600x1200x24" dbus-run-session -- python3 testes/linux.py || resultado=1
sudo apt-get remove -yq dropgoblin
test ! -e /usr/bin/dropgoblin && test ! -e /usr/lib/dropgoblin || { echo "FALHA a desinstalação deixou arquivos"; resultado=1; }
exit $resultado
