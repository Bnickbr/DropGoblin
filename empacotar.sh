#!/bin/bash
# Compila o DropGoblin no Linux e gera os instaladores .deb e .rpm em instalador/saida.
# Precisa do Blood, do clang, do lld e, no Ubuntu:
#   sudo apt install libgtk-3-dev libx11-dev fonts-texgyre curl unzip rpm
set -euo pipefail
cd "$(dirname "$0")"
versao=$(sed -n 's/.*VERSAO: str = "\([0-9.]*\)".*/\1/p' radar/versao.blood)
grep -q "version: \"$versao\"" aplicativo/package.blood || { echo "A versão não é a mesma nos dois arquivos."; exit 1; }

# A ponte com o Linux.
pronto=aplicativo/linux/pronto
mkdir -p $pronto
for parte in ponte desenho; do
    cc -std=gnu11 -O2 -fPIC -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -Wno-cast-function-type -c aplicativo/linux/$parte.c -o $pronto/$parte.o \
        $(pkg-config --cflags gtk+-3.0 gio-unix-2.0 fontconfig x11)
done
rm -f $pronto/libponte.a
ar rcs $pronto/libponte.a $pronto/ponte.o $pronto/desenho.o

# As letras têm licença livre: a Selawik é da Microsoft (OFL) e a Pagella, do GUST (GFL).
if [ ! -f $pronto/selawik.zip ]; then
    curl -fsSL -o $pronto/selawik.zip https://github.com/microsoft/Selawik/releases/download/1.01/Selawik_Release.zip
    curl -fsSL -o $pronto/selawik-licenca.txt https://raw.githubusercontent.com/microsoft/Selawik/master/LICENSE.txt
fi
echo "3f62c51e05e3b5a1e6241cf92a371f0be2ea1183aa87b30718bbd40832a8d423  $pronto/selawik.zip" | sha256sum -c -

# Sem isto, o programa só abriria em processadores com AVX2, de 2013 para cá.
export BLOOD_CPU=generic
mkdir -p instalador/saida
blood build --release aplicativo.linux.main -o $pronto/DropGoblin

# A pasta como fica no computador da pessoa.
raiz=$pronto/raiz
rm -rf $raiz
casa=$raiz/usr/lib/dropgoblin
mkdir -p $casa/{arte,rostos,som,letras} $raiz/usr/{bin,share/{applications,metainfo,doc/dropgoblin,icons/hicolor/256x256/apps}} $raiz/etc/xdg/autostart
install -m755 $pronto/DropGoblin $casa/DropGoblin
ln -s ../lib/dropgoblin/DropGoblin $raiz/usr/bin/dropgoblin
install -m644 aplicativo/icone.png $casa/
install -m644 aplicativo/arte/*.png $casa/arte/
install -m644 aplicativo/rostos/*.ico $casa/rostos/
install -m644 aplicativo/som/*.wav $casa/som/
unzip -joq $pronto/selawik.zip '*.ttf' -d $casa/letras
install -m644 "$(fc-list | grep -i texgyrepagella-bold.otf | head -1 | cut -d: -f1)" $casa/letras/
chmod 644 $casa/letras/*
install -m644 aplicativo/icone.png $raiz/usr/share/icons/hicolor/256x256/apps/dropgoblin.png
install -m644 instalador/linux/io.github.bnickbr.DropGoblin.desktop $raiz/usr/share/applications/
install -m644 instalador/linux/io.github.bnickbr.DropGoblin.metainfo.xml $raiz/usr/share/metainfo/
install -m644 instalador/linux/inicio.desktop $raiz/etc/xdg/autostart/io.github.bnickbr.DropGoblin.desktop
{ echo "DropGoblin"; echo; cat LICENSE; printf '\n\n---- Selawik ----\n\n'; cat $pronto/selawik-licenca.txt; printf '\n\n'; cat THIRD-PARTY-LICENSES.txt
  printf '\n\n---- TeX Gyre Pagella ----\n\nCopyright B. Jackowski and J. M. Nowacki (GUST). GUST Font License: https://www.gust.org.pl/fonts/licenses/GUST-FONT-LICENSE.txt\n'; } > $raiz/usr/share/doc/dropgoblin/copyright

resumo="Warns you when paid games become free"
# Ubuntu, Mint, Debian e parecidos.
mkdir -p $raiz/DEBIAN
cat > $raiz/DEBIAN/control <<FIM
Package: dropgoblin
Version: $versao
Architecture: amd64
Maintainer: Bnickbr <46764883+Bnickbr@users.noreply.github.com>
Installed-Size: $(du -sk --exclude=DEBIAN $raiz | cut -f1)
Depends: libc6 (>= 2.35), libgtk-3-0, libgdk-pixbuf-2.0-0, libfontconfig1, libx11-6, ca-certificates
Recommends: xdg-utils
Section: games
Priority: optional
Homepage: https://github.com/Bnickbr/DropGoblin
Description: $resumo
 A goblin that lives next to your clock and sniffs out paid games that are free to keep.
FIM
echo /etc/xdg/autostart/io.github.bnickbr.DropGoblin.desktop > $raiz/DEBIAN/conffiles
# Ao desinstalar, o programa aberto fecha. Em uma atualização, continua até a próxima vez.
printf '#!/bin/sh\n[ "$1" = remove ] && pkill -x DropGoblin\nexit 0\n' > $raiz/DEBIAN/prerm
chmod 755 $raiz/DEBIAN/prerm
dpkg-deb -Zxz --root-owner-group --build $raiz instalador/saida/DropGoblin-Linux.deb
rm -r $raiz/DEBIAN

# Fedora, openSUSE e parecidos.
cat > $pronto/dropgoblin.spec <<FIM
Name: dropgoblin
Version: $versao
Release: 1
Summary: $resumo
License: MIT AND OFL-1.1 AND GFL
URL: https://github.com/Bnickbr/DropGoblin
AutoReqProv: no
Requires: libgtk-3.so.0()(64bit), libfontconfig.so.1()(64bit), libX11.so.6()(64bit), ca-certificates
%description
A goblin that lives next to your clock and sniffs out paid games that are free to keep.
%install
cp -a $PWD/$raiz/. %{buildroot}/
%preun
[ "\$1" = 0 ] && pkill -x DropGoblin
exit 0
%files
/usr/bin/dropgoblin
/usr/lib/dropgoblin
/usr/share/applications/io.github.bnickbr.DropGoblin.desktop
/usr/share/metainfo/io.github.bnickbr.DropGoblin.metainfo.xml
/usr/share/icons/hicolor/256x256/apps/dropgoblin.png
/usr/share/doc/dropgoblin
%config(noreplace) /etc/xdg/autostart/io.github.bnickbr.DropGoblin.desktop
FIM
rpmbuild -bb --quiet --target x86_64 --define "_topdir $PWD/$pronto/rpm" --define "_build_id_links none" --define "__strip /bin/true" --define "_binary_payload w19.zstdio" $pronto/dropgoblin.spec
cp $pronto/rpm/RPMS/x86_64/dropgoblin-$versao-1.x86_64.rpm instalador/saida/DropGoblin-Linux.rpm
ls -l instalador/saida
