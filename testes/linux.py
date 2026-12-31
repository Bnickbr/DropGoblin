# Usa o programa do Linux como uma pessoa: pelo painel, pelo teclado, pelo mouse e pelo leitor de
# telas. Quem chama é testar.sh.
import os, signal, subprocess, sys, time
import gi
gi.require_version("Atspi", "2.0")
from gi.repository import Atspi, Gio, GLib

ID, CAMINHO = "io.github.bnickbr.DropGoblin", "/io/github/bnickbr/DropGoblin"
DADOS = os.path.expanduser("~/.local/share/DropGoblin")
FOTOS = "testes/fotos"
erros = 0
barra = Gio.bus_get_sync(Gio.BusType.SESSION)

def conferir(o, certo, detalhe=""):
    global erros
    erros += not certo
    print("ok   " if certo else "FALHA", o, detalhe, flush=True)

def rodar(*linha): return subprocess.run(linha, capture_output=True, text=True).stdout.strip()
def deixar(*linha, **mais): return subprocess.Popen(linha, env={**os.environ, **mais})

def ate(f, segundos=10):
    fim = time.time() + segundos
    while time.time() < fim:
        try:
            r = f()
            if r: return r
        except Exception: pass
        time.sleep(0.2)
    return None

def pedir(quem, onde, interface, metodo, v=None):
    return barra.call_sync(quem, onde, interface, metodo, v, None, 0, 5000, None).unpack()

def janela(): return rodar("xdotool", "search", "--onlyvisible", "--name", "^DropGoblin$").split("\n")[0]
def foto(nome): time.sleep(0.6); rodar("import", "-window", "root", f"{FOTOS}/{nome}.png")
def foto_da_janela(nome): time.sleep(0.6); rodar("import", "-window", janela(), f"{FOTOS}/{nome}.png")

def itens():
    r = pedir("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.freedesktop.DBus.Properties", "Get", GLib.Variant("(ss)", ("org.kde.StatusNotifierWatcher", "RegisteredStatusNotifierItems")))[0]
    return [x for x in r if "StatusNotifierItem" in x or x.startswith(":")]

def dono(): return pedir("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "GetNameOwner", GLib.Variant("(s)", (ID,)))[0]
def aberto():
    try: return dono()
    except GLib.Error: return None

def menu(): return [(x[0], x[1].get("label"), x[1].get("enabled")) for x in pedir(ID, "/MenuBar", "com.canonical.dbusmenu", "GetLayout", GLib.Variant("(iias)", (0, -1, [])))[1][2]]

def procurar(no, f):
    if f(no): yield no
    for i in range(no.get_child_count()):
        c = no.get_child_at_index(i)
        if c: yield from procurar(c, f)

def na_janela(nome=None, papel=None):
    for i in range(Atspi.get_desktop(0).get_child_count()):
        a = Atspi.get_desktop(0).get_child_at_index(i)
        if a and "DropGoblin" in (a.get_name() or ""):
            return [x for x in procurar(a, lambda n: (nome is None or (n.get_name() or "").startswith(nome)) and (papel is None or n.get_role_name() == papel)) if x.get_state_set().contains(Atspi.StateType.SHOWING)]
    return []

def clicar(nome):
    achados = ate(lambda: na_janela(nome))
    if not achados: conferir(f"achar {nome}", False); return
    r = achados[0].get_extents(Atspi.CoordType.SCREEN)
    rodar("xdotool", "mousemove", str(r.x + r.width // 2), str(r.y + r.height // 2), "click", "1")
    time.sleep(0.5)

def tecla(t): rodar("xdotool", "key", "--clearmodifiers", t); time.sleep(0.5)
def procurando(): return any(x.get_name().endswith("...") for x in na_janela("Farejando"))

deixar("xfwm4", "--compositor=on")
deixar("xfce4-panel", "--disable-wm-check")
time.sleep(3)
rodar("xsetroot", "-solid", "#305070")

p = deixar("dropgoblin", "--minimized")
conferir("abre só o ícone", bool(ate(aberto)) and not janela())
conferir("o ícone aparece no painel", bool(ate(itens)), str(itens() if ate(itens) else ""))
conferir("o menu do painel tem os cinco itens", bool(ate(lambda: len(menu()) == 5)), str(menu()))
t = time.time()
conferir("abrir de novo mostra o que já estava aberto", subprocess.run(["dropgoblin"]).returncode == 0 and bool(ate(janela)), f"{time.time() - t:.1f} s")
conferir("a janela fica na frente", bool(ate(lambda: rodar("xdotool", "getactivewindow") == janela())))
conferir("o leitor de telas acha os botões", len(na_janela(papel="push button")) > 3, str([x.get_name() for x in na_janela(papel="push button")][:8]))
foto("linux-0-abrindo")
time.sleep(2)
conferir("a ronda termina", bool(ate(lambda: os.path.exists(f"{DADOS}/state.json") and not procurando(), 90)))
foto("linux-1-aviso")
foto_da_janela("linux-2-gratis")
tecla("ctrl+Tab"); foto_da_janela("linux-3-promocoes")
tecla("ctrl+Tab"); foto_da_janela("linux-4-assinaturas")
tecla("ctrl+Tab")

clicar("Ajustes"); foto_da_janela("linux-5-ajustes")
clicar("Ronda diária"); foto_da_janela("linux-5b-hora")
def hora(): return next((x.get_name() for x in na_janela(papel="push button") if (x.get_name() or "").startswith("Hora")), "")
rolo = na_janela("Hora")
if rolo:
    r = rolo[0].get_extents(Atspi.CoordType.SCREEN)
    x, y, antes = r.x + r.width // 2, r.y + r.height // 2, hora()
    rodar("xdotool", "mousemove", str(x), str(y), "click", "5"); time.sleep(1)
    girou = hora()
    conferir("a roda do mouse gira a hora", girou != antes, f"{antes} -> {girou}")
    rodar("xdotool", "mousedown", "1")
    for i in range(1, 9): rodar("xdotool", "mousemove", str(x), str(y - 10 * i)); time.sleep(0.03)
    rodar("xdotool", "mouseup", "1"); time.sleep(1.5)
    conferir("arrastar também", hora() != girou, hora())
    tecla("0"); tecla("9")
    conferir("digitar também", "9" in hora(), hora())
else: conferir("achar o rolo", False, str([x.get_name() for x in na_janela(papel="push button")]))
foto_da_janela("linux-5c-hora-roda")
tecla("Escape"); time.sleep(0.5)
if na_janela("Pronto"): tecla("Escape")
conferir("Esc fecha a plaquinha, não a janela", bool(janela()))
tecla("Tab"); tecla("Tab"); foto_da_janela("linux-6-foco")

inicio = os.path.expanduser(f"~/.config/autostart/{ID}.desktop")
conferir("vem marcado para iniciar com o computador", na_janela("Iniciar com o computador")[0].get_state_set().contains(Atspi.StateType.CHECKED))
clicar("Iniciar com o computador")
conferir("desmarcar grava a escolha", "Hidden=true" in open(inicio).read())
clicar("Iniciar com o computador")
conferir("marcar de novo também", "Hidden=false" in open(inicio).read())

tecla("ctrl+Tab")
campo = ate(lambda: na_janela(papel="text"))
if campo:
    r = campo[0].get_extents(Atspi.CoordType.SCREEN)
    rodar("xdotool", "mousemove", str(r.x + 20), str(r.y + r.height // 2), "click", "1")
    rodar("xdotool", "type", "--delay", "60", "Celeste")
    foto_da_janela("linux-7-escrevendo")
    tecla("Return")
    time.sleep(1)
    conferir("a busca de um jogo acha", bool(ate(lambda: na_janela("Celeste"), 40)), str([x.get_name() for x in na_janela("Celeste")]))
    foto_da_janela("linux-8-busca")
    jogo = na_janela("Celeste. ")[0].get_extents(Atspi.CoordType.SCREEN)
    rodar("xdotool", "mousemove", str(jogo.x + 40), str(jogo.y + 20), "click", "1")
    time.sleep(1); foto_da_janela("linux-8b-desconto")
    tecla("Return")
    conferir("o jogo entra na lista, com preço", bool(ate(lambda: [x for x in na_janela() if "R$" in (x.get_name() or "")], 40)))
    time.sleep(3); foto_da_janela("linux-8c-vigiado")
else: conferir("achar o campo", False)

tecla("Escape")
conferir("Esc esconde a janela, e o programa continua", bool(ate(lambda: not janela())) and bool(aberto()))
foto("linux-9-escondida")

def no_aviso():
    for i in range(Atspi.get_desktop(0).get_child_count()):
        x = Atspi.get_desktop(0).get_child_at_index(i)
        if x and "notifyd" in (x.get_name() or ""):
            return [b for b in procurar(x, lambda n: n.get_role_name() == "push button" and n.get_name() == "DropGoblin") if b.get_state_set().contains(Atspi.StateType.SHOWING)]
    return []
aviso = ate(no_aviso)
if aviso:
    r = aviso[-1].get_extents(Atspi.CoordType.SCREEN)
    rodar("xdotool", "mousemove", str(r.x + r.width // 2), str(r.y + r.height // 2), "click", "1")
    conferir("clicar na notificação abre a janela", bool(ate(janela)))
    tecla("Escape"); ate(lambda: not janela())
else: conferir("achar a notificação", False, str([Atspi.get_desktop(0).get_child_at_index(i).get_name() for i in range(Atspi.get_desktop(0).get_child_count())]))
pedir(ID, "/StatusNotifierItem", "org.kde.StatusNotifierItem", "Activate", GLib.Variant("(ii)", (0, 0)))
conferir("clicar no ícone mostra a janela", bool(ate(janela)))
qual = {n: i for i, n, _ in menu()}
pedir(ID, "/MenuBar", "com.canonical.dbusmenu", "Event", GLib.Variant("(isvu)", (qual["Sair"], "clicked", GLib.Variant("i", 0), 0)))
conferir("Sair, no menu do painel, fecha", ate(lambda: p.poll() is not None) and p.returncode == 0, str(p.returncode))

p = deixar("dropgoblin", "--talk", "200")
conferir("o balão aparece", bool(ate(lambda: rodar("xdotool", "search", "--onlyvisible", "--class", "DropGoblin"), 15)))
foto("linux-10-balao")
rodar("dropgoblin", "--exit")
conferir("--exit fecha", bool(ate(lambda: p.poll() is not None)), str(p.returncode))

p = deixar("dropgoblin", "--minimized", XDG_CURRENT_DESKTOP="KDE")
ate(aberto); time.sleep(1)
rodar("xdotool", "mousemove", "900", "300")
pedir(ID, "/StatusNotifierItem", "org.kde.StatusNotifierItem", "ContextMenu", GLib.Variant("(ii)", (900, 300)))
time.sleep(1); rodar("xdotool", "mousemove", "960", "480")
foto("linux-11-menu")
tecla("Escape")
rodar("dropgoblin", "--exit")
conferir("fecha depois do menu", bool(ate(lambda: p.poll() is not None)))

for lingua, abrir in [("en_US.UTF-8", "Open"), ("es_MX.UTF-8", "Abrir"), ("it_IT.UTF-8", "Apri"), ("fr_CA.UTF-8", "Ouvrir"), ("C", "Open")]:
    p = deixar("dropgoblin", "--minimized", LANG=lingua)
    ate(lambda: len(menu()) == 5)
    conferir(f"idioma {lingua}", menu()[0][1] == abrir, str([x[1] for x in menu()]))
    rodar("dropgoblin", "--exit"); ate(lambda: p.poll() is not None)

for nome, linha, mais in [("linux-12-escala-130", ["dropgoblin", "--scale", "130"], {}), ("linux-13-tela-dupla", ["dropgoblin"], {"GDK_SCALE": "2"}), ("linux-14-contraste", ["dropgoblin"], {"GTK_THEME": "", "DG": ""})]:
    if "contraste" in nome: rodar("gsettings", "set", "org.gnome.desktop.a11y.interface", "high-contrast", "true")
    p = deixar(*linha, **{k: v for k, v in mais.items() if v})
    if ate(janela): time.sleep(2); foto_da_janela(nome)
    else: conferir(nome, False)
    rodar("dropgoblin", "--exit"); ate(lambda: p.poll() is not None)

print("Tudo certo no que foi conferido." if not erros else f"{erros} falha(s).")
sys.exit(erros > 0)
