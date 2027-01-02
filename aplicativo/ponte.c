// Ponte com o Windows. Só fica aqui o que o Blood 0.0.28 não faz: responder ao Windows
// de dentro da janela, montar estruturas com ponteiros e usar a API de notificações.
// O que mostrar, como desenhar e quando checar é decidido em Blood. A janela só copia
// para a tela o desenho que ele deixou pronto.
#define UNICODE
#define COBJMACROS
#include <windows.h>
#include <initguid.h>
#include <oleacc.h>
#include <uiautomation.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shellscalingapi.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <roapi.h>
#include <winstring.h>
#include <windows.data.xml.dom.h>
#include <windows.ui.notifications.h>

#define CLASSE L"DropGoblin"
#define NOME L"DropGoblin"
#define ID_APP L"Bnickbr.DropGoblin"
#define CHAVE_INICIO L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define VALOR_INICIO L"DropGoblin"

enum { RELOGIO = 1, QUADRO };
enum { ROSTOS = 8 };
// A última é o WM_DPICHANGED dos testes: o Windows não entrega o de verdade vindo de outro programa.
enum { MSG_ICONE = WM_APP + 1, MSG_MOSTRAR, MSG_SAIR, MSG_ESCALA };
// Os mesmos números estão em main.blood.
enum { FAREJAR = 105, FALA = 106, OUTRA_ABA = 116, ROLO_HORA = 600, ROLO_MINUTO, COMBINAR = 604, CANCELAR, JOGO_ACHADO = 630, FIM_DOS_ACHADOS = 635 };
// Toda plaquinha tem o botão CANCELAR, mesmo com outro nome escrito.
enum { EV_MOSTRAR = 1, EV_MENU, EV_COMANDO, EV_RELOGIO, EV_CHECOU, EV_SAIR, EV_ESCONDEU, EV_QUADRO,
       EV_TECLA, EV_RODA, EV_APERTOU, EV_ARRASTOU, EV_APARENCIA, EV_PROCUROU, EV_ESCALA, EV_SOLTOU };

// Fila própria: enquanto um menu está aberto, o Windows entrega mensagens direto à
// janela, e elas se perderiam se dependessem da fila dele.
static struct { unsigned evento, dado; } fila[32];
static int primeiro, quantos;
static HWND janela;
// O item do menu em que a pessoa está.
static int item_aceso;
static HFONT fonte;
// Os trabalhos em segundo plano: a checagem das lojas e, na aba das promoções, a busca de
// um jogo ou dos preços.
static HANDLE trabalhos[2];
// Os campos de escrever, o do jogo e o do preço, e o que cada um mostra vazio.
static HWND campos[2];
static wchar_t dicas[2][128];
static UINT msg_barra_recriada;
static NOTIFYICONDATAW icone;

// O desenho pronto: a tela comum e a dos botões acesos.
static HDC telas[2];
static HBITMAP folhas[2];
static int dpi, largura_util, altura_util, tematica;
// O tamanho em pontos, e se a escala foi pedida na abertura e não muda.
static int largura_em_pontos, altura_em_pontos, escala_fixa;
static HWND ultimo_foco;
// Onde o mouse estava, em pontos, quando a roda girou pela última vez.
static int x_da_roda;

static void anotar(unsigned evento, unsigned dado) {
    // Arrastar gera muitos avisos: só o último interessa.
    if (evento == EV_ARRASTOU && quantos && fila[(primeiro + quantos - 1) % 32].evento == EV_ARRASTOU) quantos--;
    if (quantos == 32) return;
    int i = (primeiro + quantos++) % 32;
    fila[i].evento = evento;
    fila[i].dado = dado;
}

// Há uma plaquinha aberta. Enquanto isso, só ela recebe o teclado.
static int placa_aberta(void) { return (GetWindowLongPtrW(GetDlgItem(janela, CANCELAR), GWL_STYLE) & WS_VISIBLE) != 0; }

static int e_campo(HWND h) { return h && (h == campos[0] || h == campos[1]); }

static int e_rolo(HWND h) { int id = GetDlgCtrlID(h); return id == ROLO_HORA || id == ROLO_MINUTO; }

static int e_achado(HWND h) { int id = GetDlgCtrlID(h); return id >= JOGO_ACHADO && id < FIM_DOS_ACHADOS; }

static const DWORD ESTILO = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;

static int escala(int v) { return MulDiv(v, dpi, 96); }

// A posição do mouse, em pontos: x em cima, y embaixo.
static unsigned ponto(LPARAM l) {
    int x = MulDiv((short)LOWORD(l), 96, dpi), y = MulDiv((short)HIWORD(l), 96, dpi);
    return (unsigned)(x < 0 ? 0 : x) << 16 | (y < 0 ? 0 : y);
}

static void copiar_tela(HWND h, HDC dc, int acesa, int desvio) {
    RECT r;
    GetWindowRect(h, &r);
    MapWindowPoints(NULL, janela, (POINT *)&r, 2);
    BitBlt(dc, 0, 0, r.right - r.left, r.bottom - r.top, telas[acesa], r.left, r.top - desvio, SRCCOPY);
}

// Os botões continuam sendo do Windows. Aqui só muda a aparência.
static LRESULT pintar_botao(NMCUSTOMDRAW *d) {
    if (d->dwDrawStage != CDDS_PREPAINT && d->dwDrawStage != CDDS_PREERASE) return CDRF_DODEFAULT;
    HWND h = d->hdr.hwndFrom;
    int foco = (d->uItemState & CDIS_FOCUS) && !(SendMessageW(h, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS);
    int aperta = (d->uItemState & CDIS_SELECTED) != 0;
    copiar_tela(h, d->hdc, foco || aperta || (d->uItemState & CDIS_HOT), aperta);
    return CDRF_SKIPDEFAULT;
}

static void pintar_texto(DRAWITEMSTRUCT *d) {
    if (tematica) { copiar_tela(d->hwndItem, d->hDC, 0, 0); return; }
    wchar_t s[512];
    GetWindowTextW(d->hwndItem, s, ARRAYSIZE(s));
    FillRect(d->hDC, &d->rcItem, GetSysColorBrush(COLOR_BTNFACE));
    SetTextColor(d->hDC, GetSysColor(COLOR_BTNTEXT));
    SetBkMode(d->hDC, TRANSPARENT);
    DrawTextW(d->hDC, s, -1, &d->rcItem, DT_NOPREFIX | DT_WORDBREAK);
}

// Com o campo vazio, mostra dentro dele o que dá para escrever. O texto de dica do próprio
// Windows é cinza e não se lê no fundo escuro.
static LRESULT CALLBACK proc_campo(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR dado) {
    LRESULT r = DefSubclassProc(h, m, w, l);
    if (m != WM_PAINT || GetWindowTextLengthW(h)) return r;
    RECT c;
    HideCaret(h);
    HDC dc = GetDC(h);
    HGDIOBJ antes = SelectObject(dc, fonte);
    SendMessageW(h, EM_GETRECT, 0, (LPARAM)&c);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, tematica ? RGB(0xD0, 0xB7, 0x91) : GetSysColor(COLOR_GRAYTEXT));
    DrawTextW(dc, dicas[id - 1], -1, &c, DT_NOPREFIX | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, antes);
    ReleaseDC(h, dc);
    ShowCaret(h);
    return r;
}

static void pintar_faixa(DRAWITEMSTRUCT *d);
static void medir_faixa(MEASUREITEMSTRUCT *d);
static void contornar_menu(HWND h);
static LRESULT letra_do_menu(wchar_t letra);

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    static int roda;
    PAINTSTRUCT p;
    switch (m) {
    case MSG_ICONE:
        if (l == WM_LBUTTONUP) anotar(EV_MOSTRAR, 0);
        if (l == WM_RBUTTONUP) anotar(EV_MENU, 0);
        return 0;
    case MSG_MOSTRAR: anotar(EV_MOSTRAR, (unsigned)w); return 0;
    case MSG_SAIR: anotar(EV_SAIR, 0); return 0;
    case WM_COMMAND:
        if (e_campo((HWND)l)) {
            if (HIWORD(w) == EN_CHANGE) InvalidateRect((HWND)l, NULL, TRUE);
            // O contorno do campo muda com o teclado nele.
            if (tematica && (HIWORD(w) == EN_SETFOCUS || HIWORD(w) == EN_KILLFOCUS)) anotar(EV_APARENCIA, 0);
            return 0;
        }
        if (HIWORD(w) == BN_CLICKED) anotar(EV_COMANDO, LOWORD(w));
        // O rolo com o teclado tem outra borda.
        if (HIWORD(w) == BN_SETFOCUS || HIWORD(w) == BN_KILLFOCUS) anotar(EV_APARENCIA, 0);
        return 0;
    case WM_CTLCOLOREDIT: {
        if (!tematica) break;
        static HBRUSH fundo;
        if (!fundo) fundo = CreateSolidBrush(RGB(0x1D, 0x13, 0x0D));
        SetTextColor((HDC)w, RGB(0xF6, 0xE7, 0xC8));
        SetBkColor((HDC)w, RGB(0x1D, 0x13, 0x0D));
        return (LRESULT)fundo;
    }
    case WM_TIMER:
        if (w == QUADRO) KillTimer(h, QUADRO);
        anotar(w == QUADRO ? EV_QUADRO : EV_RELOGIO, 0);
        return 0;
    case WM_CLOSE: ShowWindow(h, SW_HIDE); anotar(EV_ESCONDEU, 0); return 0;
    case WM_NOTIFY:
        if (tematica && ((NMHDR *)l)->code == NM_CUSTOMDRAW) return pintar_botao((NMCUSTOMDRAW *)l);
        return 0;
    case WM_DRAWITEM:
        if (((DRAWITEMSTRUCT *)l)->CtlType == ODT_MENU) pintar_faixa((DRAWITEMSTRUCT *)l); else pintar_texto((DRAWITEMSTRUCT *)l);
        return TRUE;
    case WM_MEASUREITEM: medir_faixa((MEASUREITEMSTRUCT *)l); return TRUE;
    case WM_MENUSELECT: item_aceso = HIWORD(w) == 0xFFFF ? 0 : LOWORD(w); return 0;
    case WM_MENUCHAR: return letra_do_menu(LOWORD(w));
    case WM_ENTERIDLE: if (w == MSGF_MENU) contornar_menu((HWND)l); return 0;
    case WM_ERASEBKGND: if (tematica) return 1; break;
    case WM_PRINTCLIENT:
        if (!tematica) break;
        BitBlt((HDC)w, 0, 0, largura_util, altura_util, telas[0], 0, 0, SRCCOPY);
        return 0;
    case WM_PAINT:
        if (!tematica) break;
        BeginPaint(h, &p);
        BitBlt(p.hdc, 0, 0, largura_util, altura_util, telas[0], 0, 0, SRCCOPY);
        EndPaint(h, &p);
        return 0;
    case WM_MOUSEWHEEL: {
        POINT c = {(short)LOWORD(l), (short)HIWORD(l)};
        ScreenToClient(h, &c);
        roda += GET_WHEEL_DELTA_WPARAM(w);
        int passos = roda / WHEEL_DELTA;
        roda -= passos * WHEEL_DELTA;
        x_da_roda = ponto(MAKELPARAM(c.x, c.y)) >> 16;
        if (passos) anotar(EV_RODA, (ponto(MAKELPARAM(c.x, c.y)) & 0xFFFF) << 16 | (-passos & 0xFFFF));
        return 0;
    }
    case WM_LBUTTONDOWN: SetCapture(h); anotar(EV_APERTOU, ponto(l)); return 0;
    case WM_MOUSEMOVE: if (GetCapture() == h) anotar(EV_ARRASTOU, ponto(l)); return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == h) anotar(EV_SOLTOU, ponto(l));
        ReleaseCapture();
        return 0;
    // Voltar para a janela devolve o foco ao botão em que você estava.
    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE) ultimo_foco = GetFocus();
        break;
    case WM_SETFOCUS: if (IsChild(h, ultimo_foco) && IsWindowVisible(ultimo_foco)) SetFocus(ultimo_foco); return 0;
    // A janela foi para outro monitor, ou a escala do Windows mudou. No meio de um arrasto não dá
    // para redesenhar: o tamanho novo espera você soltar.
    case MSG_ESCALA:
    case WM_DPICHANGED: if (!escala_fixa) anotar(EV_ESCALA, HIWORD(w)); return 0;
    case WM_SETTINGCHANGE: if (w == SPI_SETHIGHCONTRAST) anotar(EV_APARENCIA, 0); break;
    }
    if (m == msg_barra_recriada && icone.cbSize) { Shell_NotifyIconW(NIM_ADD, &icone); return 0; }
    return DefWindowProcW(h, m, w, l);
}

// Acerta tudo que depende da escala. Se a janela não couber na área útil, a escala diminui.
// Devolve o tamanho da janela com a moldura.
static SIZE medir(int nova, int dpi_da_moldura, const RECT *util) {
    RECT r = {0};
    AdjustWindowRectExForDpi(&r, ESTILO, FALSE, 0, dpi_da_moldura);
    int cabe = (util->bottom - util->top - (r.bottom - r.top)) * 96 / altura_em_pontos;
    dpi = nova > cabe ? cabe : nova;
    largura_util = escala(largura_em_pontos);
    altura_util = escala(altura_em_pontos);
    NONCLIENTMETRICSW nc = {sizeof nc};
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof nc, &nc, 0, dpi);
    HFONT antiga = fonte;
    fonte = CreateFontIndirectW(&nc.lfMessageFont);
    for (HWND h = janela ? GetWindow(janela, GW_CHILD) : NULL; h; h = GetWindow(h, GW_HWNDNEXT)) SendMessageW(h, WM_SETFONT, (WPARAM)fonte, 0);
    if (antiga) DeleteObject(antiga);
    return (SIZE){largura_util + r.right - r.left, altura_util + r.bottom - r.top};
}

// Muda a janela para outra escala, inteira dentro do monitor em que ela está. Devolve a escala usada.
int resgate_mudar_escala(int nova) {
    MONITORINFO m = {sizeof m};
    RECT r;
    GetMonitorInfoW(MonitorFromWindow(janela, MONITOR_DEFAULTTONEAREST), &m);
    SIZE t = medir(nova, GetDpiForWindow(janela), &m.rcWork);
    GetWindowRect(janela, &r);
    int x = min(r.left, m.rcWork.right - t.cx), y = min(r.top, m.rcWork.bottom - t.cy);
    SetWindowPos(janela, NULL, max(x, m.rcWork.left), max(y, m.rcWork.top), t.cx, t.cy, SWP_NOZORDER | SWP_NOACTIVATE);
    return dpi;
}

// "porcento" é a escala pedida, ou 0 para a do Windows. Se a janela não couber na tela, a
// escala diminui. Devolve a escala usada, em que 96 é 100%, ou 0 se falhar.
int resgate_criar_janela(int largura, int altura, int porcento) {
    INITCOMMONCONTROLSEX cc = {sizeof cc, ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&cc);
    HINSTANCE eu = GetModuleHandleW(NULL);
    WNDCLASSW c = {0};
    c.lpfnWndProc = proc;
    c.hInstance = eu;
    c.lpszClassName = CLASSE;
    c.hCursor = LoadCursorW(NULL, IDC_ARROW);
    c.hIcon = LoadIconW(eu, MAKEINTRESOURCEW(1));
    c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    if (!RegisterClassW(&c)) return 0;
    msg_barra_recriada = RegisterWindowMessageW(L"TaskbarCreated");
    RECT util;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &util, 0);
    largura_em_pontos = largura;
    altura_em_pontos = altura;
    escala_fixa = porcento != 0;
    SIZE s = medir(porcento ? MulDiv(96, porcento, 100) : (int)GetDpiForSystem(), GetDpiForSystem(), &util);
    janela = CreateWindowExW(WS_EX_CONTROLPARENT, CLASSE, NOME, ESTILO, (util.left + util.right - s.cx) / 2,
                             (util.top + util.bottom - s.cy) / 2, s.cx, s.cy, NULL, NULL, eu, NULL);
    return janela ? dpi : 0;
}

// De quanto em quanto tempo o programa olha o relógio.
void resgate_minuto(int ms) { SetTimer(janela, RELOGIO, ms, NULL); }

// Pede ao leitor de telas que leia este texto quando ele mudar, sem interromper o que estiver lendo.
static void avisar_quando_mudar(HWND h) {
    IAccPropServices *s = NULL;
    VARIANT v = {.vt = VT_I4, .lVal = Polite};
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(CoCreateInstance(&CLSID_AccPropServices, NULL, CLSCTX_INPROC_SERVER, &IID_IAccPropServices, (void **)&s))) return;
    IAccPropServices_SetHwndProp(s, h, OBJID_CLIENT, CHILDID_SELF, LiveSetting_Property_GUID, v);
    IAccPropServices_Release(s);
}

// tipo: 0 texto, 1 botão, 2 caixa de marcar, 3 botão que o Tab pula, 4 campo de escrever,
// 5 rolo de números
int resgate_controle(int tipo, int id) {
    static const DWORD estilos[] = {SS_OWNERDRAW, WS_TABSTOP | BS_PUSHBUTTON | BS_MULTILINE, WS_TABSTOP | BS_AUTOCHECKBOX, BS_PUSHBUTTON,
                                    WS_TABSTOP | ES_AUTOHSCROLL, WS_TABSTOP | BS_PUSHBUTTON | BS_NOTIFY};
    HWND h = CreateWindowExW(tipo == 4 ? WS_EX_CLIENTEDGE : 0, tipo == 4 ? WC_EDITW : tipo ? WC_BUTTONW : WC_STATICW, L"", WS_CHILD | WS_CLIPSIBLINGS | estilos[tipo],
                             0, 0, 0, 0, janela, (HMENU)(INT_PTR)id, NULL, NULL);
    if (h) SendMessageW(h, WM_SETFONT, (WPARAM)fonte, 0);
    if (h && id == FALA) avisar_quando_mudar(h);
    if (h && tipo == 4) {
        int n = campos[0] != NULL;
        campos[n] = h;
        SendMessageW(h, EM_SETLIMITTEXT, 300, 0);
        SetWindowSubclass(h, proc_campo, n + 1, 0);
    }
    return h != NULL;
}

// Largura 0 esconde.
void resgate_lugar(int id, int x, int y, int l, int a) {
    HWND h = GetDlgItem(janela, id);
    if (l == 0 && h == GetFocus()) SetFocus(janela);
    SetWindowPos(h, NULL, escala(x), escala(y), escala(x + l) - escala(x), escala(y + a) - escala(y),
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW | (l ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
}

// Só troca o que mudou: o leitor de telas lê de novo cada texto trocado.
void resgate_texto(int id, const wchar_t *texto) {
    wchar_t antes[512];
    HWND h = GetDlgItem(janela, id);
    GetWindowTextW(h, antes, ARRAYSIZE(antes));
    if (!lstrcmpW(antes, texto)) return;
    SetWindowTextW(h, texto);
    if (id == FALA) NotifyWinEvent(EVENT_OBJECT_LIVEREGIONCHANGED, h, OBJID_CLIENT, CHILDID_SELF);
}

void resgate_dica(int id, const wchar_t *texto) {
    HWND h = GetDlgItem(janela, id);
    lstrcpynW(dicas[h == campos[1]], texto, ARRAYSIZE(dicas[0]));
    InvalidateRect(h, NULL, TRUE);
}

void resgate_ler_campo(int id, wchar_t *texto, int tamanho) { GetWindowTextW(GetDlgItem(janela, id), texto, tamanho); }

// O que está na área de transferência, só quando a pessoa pede. Sem texto, fica vazio.
void resgate_ler_copiado(wchar_t *texto, int tamanho) {
    texto[0] = 0;
    if (!OpenClipboard(janela)) return;
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *s = h ? GlobalLock(h) : NULL;
    if (s) {
        // Outro programa pode ter posto ali um texto sem o zero do fim.
        size_t cabem = GlobalSize(h) / sizeof(wchar_t);
        int i = 0;
        while (i < tamanho - 1 && (size_t)i < cabem && s[i]) { texto[i] = s[i]; i++; }
        texto[i] = 0;
        GlobalUnlock(h);
    }
    CloseClipboard();
}

int resgate_x_da_roda(void) { return x_da_roda; }
int resgate_com_foco(int id) { return GetFocus() == GetDlgItem(janela, id); }
int resgate_marcada(int id) { return IsDlgButtonChecked(janela, id) == BST_CHECKED; }
void resgate_marcar(int id, int sim) { CheckDlgButton(janela, id, sim ? BST_CHECKED : BST_UNCHECKED); }

// Leva o foco do teclado a um botão e deixa claro onde ele está.
void resgate_focar(int id) {
    SendMessageW(janela, WM_CHANGEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS), 0);
    HWND h = GetDlgItem(janela, id);
    // Atrás de outra janela, o foco espera você voltar.
    if (GetForegroundWindow() == janela) SetFocus(h); else ultimo_foco = h;
    if (e_campo(h)) SendMessageW(h, EM_SETSEL, 0, -1);
}

int resgate_alto_contraste(void) {
    HIGHCONTRASTW c = {sizeof c};
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof c, &c, 0) && (c.dwFlags & HCF_HIGHCONTRASTON);
}

// Onde o Blood desenha: 0 é a tela comum, e 1, a dos botões acesos.
HDC resgate_tela(int qual) {
    if (telas[qual]) return telas[qual];
    BITMAPINFO b = {{sizeof b.bmiHeader, largura_util, -altura_util, 1, 32, BI_RGB}};
    void *pontos;
    telas[qual] = CreateCompatibleDC(NULL);
    folhas[qual] = CreateDIBSection(telas[qual], &b, DIB_RGB_COLORS, &pontos, NULL, 0);
    SelectObject(telas[qual], folhas[qual]);
    return telas[qual];
}

// Mostra o que foi desenhado. Com 0, usa a aparência comum do Windows.
void resgate_pintar(int sim) {
    if (tematica != sim) {
        // O contorno do campo faz parte do desenho.
        for (int i = 0; i < 2; i++) {
            SetWindowLongPtrW(campos[i], GWL_EXSTYLE, sim ? 0 : WS_EX_CLIENTEDGE);
            SetWindowPos(campos[i], NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
        // Barra de título na cor da toca, no Windows 11. O 10 só escurece.
        BOOL escura = sim;
        COLORREF fundo = sim ? RGB(0x12, 0x0E, 0x18) : DWMWA_COLOR_DEFAULT, letra = sim ? RGB(0xF6, 0xE7, 0xC8) : DWMWA_COLOR_DEFAULT;
        DwmSetWindowAttribute(janela, DWMWA_USE_IMMERSIVE_DARK_MODE, &escura, sizeof escura);
        DwmSetWindowAttribute(janela, DWMWA_CAPTION_COLOR, &fundo, sizeof fundo);
        DwmSetWindowAttribute(janela, DWMWA_TEXT_COLOR, &letra, sizeof letra);
    }
    tematica = sim;
    RedrawWindow(janela, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | (sim ? RDW_NOERASE : RDW_ERASE));
}

// Com a janela escondida, o desenho não ocupa memória.
void resgate_soltar_telas(void) {
    for (int i = 0; i < 2; i++) {
        if (!telas[i]) continue;
        DeleteDC(telas[i]);
        DeleteObject(folhas[i]);
        telas[i] = NULL;
    }
}

void resgate_mostrar(void) {
    ShowWindow(janela, IsIconic(janela) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(janela);
}

// Abre por cima das outras janelas sem tirar o teclado de quem está digitando.
void resgate_aparecer(void) {
    ShowWindow(janela, SW_SHOWNOACTIVATE);
    SetWindowPos(janela, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetWindowPos(janela, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

// Toca um som guardado no programa, sem esperar ele acabar.
void resgate_som(int n) {
    HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(n), RT_RCDATA);
    if (r) PlaySoundW(LockResource(LoadResource(NULL, r)), NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

int resgate_visivel(void) { return IsWindowVisible(janela) && !IsIconic(janela); }

// Os desenhos do goblin estão no programa, numerados a partir de 1.
static HICON rosto(int n) {
    static HICON prontos[ROSTOS + 1];
    if (n < 1 || n > ROSTOS) return NULL;
    if (!prontos[n]) prontos[n] = LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(n), IMAGE_ICON,
                                             GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    return prontos[n];
}

// Troca a expressão do goblin perto do relógio.
void resgate_rosto(int n) {
    HICON novo = rosto(n);
    if (!novo || !icone.cbSize) return;
    icone.hIcon = novo;
    Shell_NotifyIconW(NIM_MODIFY, &icone);
}

// Avisa uma vez, daqui a tantos milissegundos, que é hora do próximo desenho.
void resgate_proximo_quadro(int ms) { SetTimer(janela, QUADRO, ms, NULL); }

// Quem desliga os efeitos de animação do Windows não quer nada se mexendo.
int resgate_pode_animar(void) {
    BOOL sim = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &sim, 0);
    return sim;
}

// Cria o ícone perto do relógio ou troca o texto dele.
int resgate_icone(const wchar_t *dica) {
    int novo = !icone.cbSize;
    icone.cbSize = sizeof icone;
    icone.hWnd = janela;
    icone.uID = 1;
    icone.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    icone.uCallbackMessage = MSG_ICONE;
    if (novo) icone.hIcon = rosto(1);
    if (!icone.hIcon) icone.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    lstrcpynW(icone.szTip, dica, ARRAYSIZE(icone.szTip));
    return Shell_NotifyIconW(novo ? NIM_ADD : NIM_MODIFY, &icone);
}

// O balão perto do relógio: uma janelinha que não rouba o teclado nem o clique de ninguém, e some
// sozinha. O Blood desenha nos pontos dela, com transparência.
static HWND balao;
static HDC tela_do_balao;
static HBITMAP folha_do_balao;
static SIZE tamanho_do_balao;
static POINT lugar_do_balao;
static int bico_do_balao;

void resgate_balao_fechar(void) {
    if (!balao) return;
    DestroyWindow(balao);
    balao = NULL;
}

static LRESULT CALLBACK proc_balao(HWND h, UINT m, WPARAM w, LPARAM l) {
    POINT p;
    RECT r;
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_LBUTTONUP: resgate_balao_fechar(); return 0;
    case WM_TIMER:
        // Com o mouse em cima, alguém ainda está lendo.
        if (GetCursorPos(&p) && GetWindowRect(h, &r) && PtInRect(&r, p)) { SetTimer(h, 1, 1000, NULL); return 0; }
        resgate_balao_fechar();
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void achar_icone(RECT *r, MONITORINFO *m, UINT *d) {
    NOTIFYICONIDENTIFIER i = {sizeof i, janela, 1};
    UINT y;
    POINT zero = {0};
    HMONITOR qual;
    m->cbSize = sizeof *m;
    if (SUCCEEDED(Shell_NotifyIconGetRect(&i, r)) && r->right > r->left) qual = MonitorFromRect(r, MONITOR_DEFAULTTONEAREST);
    else {
        // Sem saber do ícone, vale o canto do relógio.
        qual = MonitorFromPoint(zero, MONITOR_DEFAULTTOPRIMARY);
        GetMonitorInfoW(qual, m);
        *r = (RECT){m->rcWork.right - 60, m->rcWork.bottom, m->rcWork.right - 40, m->rcWork.bottom + 20};
    }
    GetMonitorInfoW(qual, m);
    if (FAILED(GetDpiForMonitor(qual, MDT_EFFECTIVE_DPI, d, &y))) *d = 96;
}

// A escala do monitor em que o ícone está.
int resgate_balao_escala(void) {
    RECT r;
    MONITORINFO m;
    UINT d;
    achar_icone(&r, &m, &d);
    return escala_fixa ? dpi : (int)d;
}

// Prepara um balão deste tamanho e devolve os pontos em que o Blood desenha, ou 0.
void *resgate_balao_tela(int largura, int altura) {
    RECT r;
    MONITORINFO m;
    UINT d;
    void *pontos = NULL;
    achar_icone(&r, &m, &d);
    int folga = MulDiv(8, d, 96), meio = (r.left + r.right) / 2;
    int x = min(meio - largura * 3 / 4, m.rcWork.right - largura - folga);
    int y = min(r.top, m.rcWork.bottom) - altura;
    // Com a barra do Windows em cima, o balão fica embaixo dela.
    int embaixo = y < m.rcWork.top;
    x = max(x, m.rcWork.left + folga);
    if (embaixo) y = max(r.bottom, m.rcWork.top);
    lugar_do_balao = (POINT){x, y};
    tamanho_do_balao = (SIZE){largura, altura};
    // O bico aponta para o ícone. Negativo se o ícone está em cima.
    bico_do_balao = max(MulDiv(30, d, 96), min(meio - x, largura - MulDiv(30, d, 96)));
    if (embaixo) bico_do_balao = -bico_do_balao;
    BITMAPINFO b = {{sizeof b.bmiHeader, largura, -altura, 1, 32, BI_RGB}};
    tela_do_balao = CreateCompatibleDC(NULL);
    folha_do_balao = CreateDIBSection(tela_do_balao, &b, DIB_RGB_COLORS, &pontos, NULL, 0);
    if (folha_do_balao) SelectObject(tela_do_balao, folha_do_balao);
    return pontos;
}

int resgate_balao_bico(void) { return bico_do_balao; }

unsigned resgate_cor_do_sistema(int qual) {
    DWORD c = GetSysColor(qual);
    return (0xFF000000 | GetRValue(c) << 16 | GetGValue(c) << 8 | GetBValue(c));
}

// Mostra o que foi desenhado, por tantos milissegundos. O texto é para o leitor de telas.
void resgate_balao_mostrar(const wchar_t *texto, int ms) {
    static int pronta;
    WNDCLASSW c = {0};
    c.lpfnWndProc = proc_balao;
    c.hInstance = GetModuleHandleW(NULL);
    c.hCursor = LoadCursorW(NULL, IDC_ARROW);
    c.lpszClassName = L"DropGoblinBalao";
    if (!pronta) pronta = RegisterClassW(&c) != 0;
    resgate_balao_fechar();
    balao = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, texto, WS_POPUP, 0, 0, 1, 1, NULL, NULL, c.hInstance, NULL);
    POINT zero = {0};
    BLENDFUNCTION mistura = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    GdiFlush();
    if (balao && UpdateLayeredWindow(balao, NULL, &lugar_do_balao, &tamanho_do_balao, tela_do_balao, &zero, 0, &mistura, ULW_ALPHA)) {
        ShowWindow(balao, SW_SHOWNOACTIVATE);
        SetTimer(balao, 1, ms, NULL);
        NotifyWinEvent(EVENT_SYSTEM_ALERT, balao, OBJID_CLIENT, CHILDID_SELF);
    } else resgate_balao_fechar();
    DeleteDC(tela_do_balao);
    DeleteObject(folha_do_balao);
}

// Se alguém mexeu no computador nos últimos cinco minutos.
int resgate_tem_gente(void) {
    LASTINPUTINFO u = {sizeof u};
    return !GetLastInputInfo(&u) || GetTickCount() - u.dwTime < 5 * 60 * 1000;
}

// Um menu é montado item a item e depois aberto. O item 0 é uma linha separadora.
static HMENU menu;

// O menu continua sendo do Windows, que cuida do teclado e de fechar ao clicar fora. No visual
// do goblin, cada item só copia a sua faixa do desenho: a comum ou a acesa.
typedef struct { MSAAMENUINFO leitor; wchar_t texto[64]; int y, altura; } Faixa;
static Faixa faixas[8];
static int quantas_faixas, largura_do_menu, dpi_do_menu;
static HWND janela_do_menu;
static const COLORREF CONTORNO_DO_MENU = RGB(0x2C, 0x1B, 0x0C);
static HDC telas_do_menu[2];
static HBITMAP folhas_do_menu[2];

// A escala do monitor em que o menu vai abrir.
int resgate_menu_escala(void) {
    POINT p;
    UINT x = 96, y;
    GetCursorPos(&p);
    GetDpiForMonitor(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &x, &y);
    dpi_do_menu = x;
    return escala_fixa ? dpi : dpi_do_menu;
}

// Onde o Blood desenha o menu: 0 é o comum, e 1, o das linhas acesas.
HDC resgate_menu_tela(int qual, int largura, int altura) {
    BITMAPINFO b = {{sizeof b.bmiHeader, largura, -altura, 1, 32, BI_RGB}};
    void *pontos;
    largura_do_menu = largura;
    telas_do_menu[qual] = CreateCompatibleDC(NULL);
    folhas_do_menu[qual] = CreateDIBSection(telas_do_menu[qual], &b, DIB_RGB_COLORS, &pontos, NULL, 0);
    SelectObject(telas_do_menu[qual], folhas_do_menu[qual]);
    return telas_do_menu[qual];
}

// Um item desenhado. O de número 0 é só enfeite: o teclado passa por ele.
void resgate_menu_faixa(int id, const wchar_t *texto, int y, int altura, int parada) {
    if (!menu) menu = CreatePopupMenu();
    if (quantas_faixas == ARRAYSIZE(faixas)) return;
    Faixa *f = &faixas[quantas_faixas++];
    lstrcpynW(f->texto, texto, ARRAYSIZE(f->texto));
    f->y = y;
    f->altura = altura;
    // É por aqui que o leitor de telas sabe o nome de um item desenhado.
    f->leitor = (MSAAMENUINFO){MSAA_MENU_SIG, lstrlenW(f->texto), f->texto};
    MENUITEMINFOW i = {sizeof i, MIIM_ID | MIIM_FTYPE | MIIM_STATE | MIIM_DATA};
    i.fType = MFT_OWNERDRAW | (id ? 0 : MFT_SEPARATOR);
    i.fState = parada ? MFS_GRAYED : MFS_ENABLED;
    i.wID = id;
    i.dwItemData = (ULONG_PTR)f;
    InsertMenuItemW(menu, GetMenuItemCount(menu), TRUE, &i);
}

static void pintar_faixa(DRAWITEMSTRUCT *d) {
    Faixa *f = (Faixa *)d->itemData;
    int acesa = (d->itemState & ODS_SELECTED) && !(d->itemState & (ODS_GRAYED | ODS_DISABLED));
    int cabe = d->rcItem.right - d->rcItem.left;
    // Se o Windows der menos espaço que o pedido, o desenho encolhe em vez de ser cortado.
    SetStretchBltMode(d->hDC, HALFTONE);
    StretchBlt(d->hDC, d->rcItem.left, d->rcItem.top, min(cabe, largura_do_menu), f->altura, telas_do_menu[acesa], 0, f->y, largura_do_menu, f->altura, SRCCOPY);
}

static void medir_faixa(MEASUREITEMSTRUCT *d) {
    // O Windows soma o espaço do sinal de marcado, que este menu não usa.
    d->itemWidth = largura_do_menu - (GetSystemMetricsForDpi(SM_CXMENUCHECK, dpi_do_menu) - 1);
    d->itemHeight = ((Faixa *)d->itemData)->altura;
}

// O contorno que o Windows põe no menu é claro. Aqui ele fica da cor da madeira.
static void pintar_contorno(HWND h, HDC dc) {
    RECT r;
    GetWindowRect(h, &r);
    OffsetRect(&r, -r.left, -r.top);
    HBRUSH b = CreateSolidBrush(CONTORNO_DO_MENU);
    FrameRect(dc, &r, b);
    DeleteObject(b);
}

// O Windows desenha o contorno de dois jeitos: direto, e em uma cópia, ao animar a abertura.
static LRESULT CALLBACK proc_menu(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR dado) {
    LRESULT resposta = DefSubclassProc(h, m, w, l);
    if (m == WM_PRINT && (l & PRF_NONCLIENT)) pintar_contorno(h, (HDC)w);
    if (m == WM_NCPAINT) {
        HDC dc = GetWindowDC(h);
        pintar_contorno(h, dc);
        ReleaseDC(h, dc);
    }
    return resposta;
}

static void contornar_menu(HWND h) {
    if (!quantas_faixas) return;
    if (h != janela_do_menu) {
        COLORREF cor = CONTORNO_DO_MENU;
        janela_do_menu = h;
        DwmSetWindowAttribute(h, DWMWA_BORDER_COLOR, &cor, sizeof cor);
        SetWindowSubclass(h, proc_menu, 1, 0);
    }
    HDC dc = GetWindowDC(h);
    pintar_contorno(h, dc);
    ReleaseDC(h, dc);
}

// A letra que a pessoa apertou escolhe o item que começa com ela, como nos menus comuns.
static LRESULT letra_do_menu(wchar_t letra) {
    int quantos_com_ela = 0, proximo = 0;
    // O número do item é também a posição dele. Começa depois do aceso, e dá a volta.
    for (int n = quantas_faixas; n > 0; n--) {
        int i = (item_aceso + n) % quantas_faixas;
        if (!GetMenuItemID(menu, i) || CompareStringOrdinal(faixas[i].texto, 1, &letra, 1, TRUE) != CSTR_EQUAL) continue;
        quantos_com_ela++;
        proximo = i;
    }
    // Com mais de um, a letra só anda entre eles, e o Enter escolhe.
    return MAKELRESULT(proximo, !quantos_com_ela ? MNC_IGNORE : quantos_com_ela > 1 ? MNC_SELECT : MNC_EXECUTE);
}

static void soltar_menu(void) {
    DestroyMenu(menu);
    menu = NULL;
    quantas_faixas = 0;
    for (int i = 0; i < 2; i++) {
        if (!telas_do_menu[i]) continue;
        DeleteDC(telas_do_menu[i]);
        DeleteObject(folhas_do_menu[i]);
        telas_do_menu[i] = NULL;
    }
}

void resgate_menu_item(int id, const wchar_t *texto) {
    if (!menu) menu = CreatePopupMenu();
    if (id) AppendMenuW(menu, MF_STRING, id, texto);
    else AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
}

// Abre em cima de um controle; no ponteiro do mouse, com 0; ou, com -1, onde o último abriu.
// Devolve o número do item escolhido, ou 0.
int resgate_menu_abrir(int onde) {
    static POINT p;
    static UINT lado;
    RECT r;
    if (onde > 0 && GetWindowRect(GetDlgItem(janela, onde), &r)) {
        p = (POINT){r.left, r.top};
        lado = TPM_BOTTOMALIGN;
    } else if (!onde) {
        GetCursorPos(&p);
        lado = 0;
    }
    SetForegroundWindow(janela);  // sem isto, o menu não fecha ao clicar fora
    HBRUSH madeira = NULL;
    if (quantas_faixas) {
        // A beirada que o Windows deixa em volta dos itens.
        madeira = CreateSolidBrush(RGB(0x3C, 0x27, 0x18));
        MENUINFO m = {sizeof m, MIM_BACKGROUND | MIM_STYLE, MNS_NOCHECK, 0, madeira};
        SetMenuInfo(menu, &m);
    }
    int n = TrackPopupMenu(menu, TPM_RETURNCMD | lado, p.x, p.y, 0, janela, NULL);
    // O Windows pode guardar a janela do menu para o próximo.
    if (IsWindow(janela_do_menu)) RemoveWindowSubclass(janela_do_menu, proc_menu, 1);
    janela_do_menu = NULL;
    soltar_menu();
    if (madeira) DeleteObject(madeira);
    return n;
}

// Setas, Home, End e páginas andam pelas listas. Quem decide para onde é o Blood.
static int tecla(MSG *m) {
    // O rolo é um botão, mas quem cuida do arrasto é a janela.
    if ((m->message == WM_LBUTTONDOWN || m->message == WM_LBUTTONDBLCLK) && GetParent(m->hwnd) == janela && e_rolo(m->hwnd)) {
        POINT c = {(short)LOWORD(m->lParam), (short)HIWORD(m->lParam)};
        MapWindowPoints(m->hwnd, janela, &c, 1);
        SetFocus(m->hwnd);
        SendMessageW(janela, WM_LBUTTONDOWN, m->wParam, MAKELPARAM(c.x, c.y));
        return 1;
    }
    if (m->message == WM_KEYDOWN && (m->hwnd == janela || IsChild(janela, m->hwnd)) && placa_aberta()) {
        unsigned t = (unsigned)m->wParam;
        int solto = m->hwnd == janela || e_rolo(m->hwnd);
        if (t >= VK_NUMPAD0 && t <= VK_NUMPAD9) t += '0' - VK_NUMPAD0;
        if (t == VK_ESCAPE) { anotar(EV_COMANDO, CANCELAR); return 1; }
        if (t == VK_F5 || t == VK_TAB && GetKeyState(VK_CONTROL) < 0) return 1;
        if (t == VK_RETURN && solto) { if (!(m->lParam & 1 << 30)) anotar(EV_COMANDO, COMBINAR); return 1; }
        if (solto && (t >= '0' && t <= '9' || t >= VK_PRIOR && t <= VK_DOWN) || e_achado(m->hwnd) && t >= VK_PRIOR && t <= VK_DOWN && t != VK_LEFT && t != VK_RIGHT) {
            anotar(EV_TECLA, (m->hwnd == janela ? 0 : GetDlgCtrlID(m->hwnd)) << 16 | t);
            return 1;
        }
        if (t != VK_RETURN) return 0;
    }
    // Enter aperta o botão em que você está, mesmo que tenha chegado a ele pelas setas. No
    // campo, é como apertar o botão ao lado dele.
    if (m->message == WM_KEYDOWN && m->wParam == VK_RETURN && IsChild(janela, m->hwnd)) {
        if (m->lParam & 1 << 30) return 1;
        if (e_campo(m->hwnd)) anotar(EV_COMANDO, GetDlgCtrlID(m->hwnd));
        else SendMessageW(m->hwnd, BM_CLICK, 0, 0);
        return 1;
    }
    if (m->message == WM_KEYDOWN && (m->hwnd == janela || IsChild(janela, m->hwnd))) {
        if (m->wParam == VK_ESCAPE) { PostMessageW(janela, WM_CLOSE, 0, 0); return 1; }
        if (m->wParam == VK_F5) { anotar(EV_COMANDO, FAREJAR); return 1; }
        if (m->wParam == VK_TAB && GetKeyState(VK_CONTROL) < 0) { anotar(EV_COMANDO, OUTRA_ABA); return 1; }
    }
    if (e_campo(m->hwnd)) return 0;
    if (m->message != WM_KEYDOWN || m->wParam < VK_PRIOR || m->wParam > VK_DOWN || m->wParam == VK_LEFT || m->wParam == VK_RIGHT) return 0;
    if (m->hwnd != janela && !IsChild(janela, m->hwnd)) return 0;
    anotar(EV_TECLA, (m->hwnd == janela ? 0 : GetDlgCtrlID(m->hwnd)) << 16 | (unsigned)m->wParam);
    return 1;
}

// Dorme até algo acontecer. Devolve o evento na metade de cima e o dado na de baixo.
unsigned long long resgate_esperar(void) {
    MSG m;
    for (;;) {
        while (!quantos && PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            if (tecla(&m) || IsDialogMessageW(janela, &m)) continue;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (quantos) {
            unsigned long long r = (unsigned long long)fila[primeiro].evento << 32 | fila[primeiro].dado;
            primeiro = (primeiro + 1) % 32;
            quantos--;
            return r;
        }
        HANDLE ativos[2];
        int quais[2];
        DWORD n = 0;
        for (int i = 0; i < 2; i++) if (trabalhos[i]) { ativos[n] = trabalhos[i]; quais[n++] = i; }
        DWORD acabou = MsgWaitForMultipleObjectsEx(n, ativos, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE) - WAIT_OBJECT_0;
        if (acabou < n) {
            DWORD codigo = 1;
            GetExitCodeProcess(ativos[acabou], &codigo);
            CloseHandle(ativos[acabou]);
            trabalhos[quais[acabou]] = NULL;
            anotar(quais[acabou] ? EV_PROCUROU : EV_CHECOU, codigo ? 1 : 0);
        }
    }
}

// O endereço do programa. Um caminho comprido demais viria cortado, e apontaria para outro arquivo.
static int onde_estou(wchar_t eu[MAX_PATH]) {
    DWORD n = GetModuleFileNameW(NULL, eu, MAX_PATH);
    return n > 0 && n < MAX_PATH;
}

// Se o Windows 11 deixou o ícone atrás da setinha. Só quem usa pode tirá-lo de lá: aqui a escolha
// dele é lida, nunca mudada. O Windows não documenta este lugar: sem achá-lo, a resposta é não.
int resgate_icone_escondido(void) {
    wchar_t eu[MAX_PATH], dele[MAX_PATH], nome[64];
    HKEY raiz;
    int escondido = 0;
    if (!onde_estou(eu) || RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\NotifyIconSettings", 0, KEY_READ, &raiz) != ERROR_SUCCESS) return 0;
    for (DWORD i = 0, n = ARRAYSIZE(nome); RegEnumKeyExW(raiz, i, nome, &n, NULL, NULL, NULL, NULL) == ERROR_SUCCESS; i++, n = ARRAYSIZE(nome)) {
        DWORD bytes = sizeof dele, a_vista = 0, quatro = sizeof a_vista;
        if (RegGetValueW(raiz, nome, L"ExecutablePath", RRF_RT_REG_SZ, NULL, dele, &bytes) != ERROR_SUCCESS || lstrcmpiW(eu, dele)) continue;
        RegGetValueW(raiz, nome, L"IsPromoted", RRF_RT_REG_DWORD, NULL, &a_vista, &quatro);
        escondido = !a_vista;
        break;
    }
    RegCloseKey(raiz);
    return escondido;
}

// O que usa a internet roda em outro processo: a janela não trava e a memória da consulta é
// devolvida. 0: checa as lojas. 1: procura um jogo. 2: olha os preços.
// 3: lê os anúncios das assinaturas.
int resgate_trabalhar(int qual) {
    static const wchar_t *modos[] = {L"--check", L"--search", L"--prices", L"--subs"};
    HANDLE *vaga = &trabalhos[qual > 0];
    wchar_t eu[MAX_PATH], linha[MAX_PATH + 32];
    if (*vaga || !onde_estou(eu)) return 0;
    wsprintfW(linha, L"\"%s\" %s", eu, modos[qual]);
    STARTUPINFOW s = {sizeof s};
    PROCESS_INFORMATION p;
    if (!CreateProcessW(eu, linha, NULL, NULL, FALSE, 0, NULL, NULL, &s, &p)) return 0;
    CloseHandle(p.hThread);
    *vaga = p.hProcess;
    return 1;
}

void resgate_encerrar(void) {
    resgate_balao_fechar();
    Shell_NotifyIconW(NIM_DELETE, &icone);
    DestroyWindow(janela);
}

// Fala com o programa que já está aberto. 0: mostrar. 1: mostrar as promoções. 2: sair. 3: mostrar as assinaturas.
// Devolve 0 se não há nenhum.
int resgate_chamar_aberto(int pedido) {
    int sair = pedido == 2;
    HWND h = FindWindowW(CLASSE, NULL);
    if (!h) return 0;
    // Só a janela do programa pode vir para a frente.
    DWORD dono = 0;
    GetWindowThreadProcessId(h, &dono);
    AllowSetForegroundWindow(dono);
    PostMessageW(h, sair ? MSG_SAIR : MSG_MOSTRAR, pedido, 0);
    for (int i = 0; sair && i < 50 && FindWindowW(CLASSE, NULL); i++) Sleep(100);
    return 1;
}

int resgate_inicia_com_windows(void) {
    return RegGetValueW(HKEY_CURRENT_USER, CHAVE_INICIO, VALOR_INICIO, RRF_RT_REG_SZ, NULL, NULL, NULL) == ERROR_SUCCESS;
}

static LSTATUS gravar(const wchar_t *chave, const wchar_t *valor, const wchar_t *texto) {
    return RegSetKeyValueW(HKEY_CURRENT_USER, chave, valor, REG_SZ, texto, (lstrlenW(texto) + 1) * sizeof *texto);
}

int resgate_iniciar_com_windows(int sim) {
    wchar_t eu[MAX_PATH], linha[MAX_PATH + 32];
    if (!sim) return RegDeleteKeyValueW(HKEY_CURRENT_USER, CHAVE_INICIO, VALOR_INICIO) == ERROR_SUCCESS;
    if (!onde_estou(eu)) return 0;
    wsprintfW(linha, L"\"%s\" --minimized", eu);
    return gravar(CHAVE_INICIO, VALOR_INICIO, linha) == ERROR_SUCCESS;
}

// O Windows só aceita notificações de programas com nome registrado. O endereço
// dropgoblin: é o que o clique na notificação abre. Tudo na conta do usuário.
int resgate_registrar(void) {
    wchar_t eu[MAX_PATH], linha[MAX_PATH + 32];
    if (!onde_estou(eu)) return 0;
    wsprintfW(linha, L"\"%s\" \"%%1\"", eu);
    // O desenho da notificação fica ao lado do programa, com o mesmo nome.
    lstrcpyW(eu + lstrlenW(eu) - 3, L"png");
    if (GetFileAttributesW(eu) != INVALID_FILE_ATTRIBUTES)
        gravar(L"Software\\Classes\\AppUserModelId\\" ID_APP, L"IconUri", eu);
    return gravar(L"Software\\Classes\\AppUserModelId\\" ID_APP, L"DisplayName", NOME) == ERROR_SUCCESS
        && gravar(L"Software\\Classes\\dropgoblin", NULL, L"URL:" NOME) == ERROR_SUCCESS
        && gravar(L"Software\\Classes\\dropgoblin", L"URL Protocol", L"") == ERROR_SUCCESS
        && gravar(L"Software\\Classes\\dropgoblin\\shell\\open\\command", NULL, linha) == ERROR_SUCCESS;
}

typedef __x_ABI_CWindows_CData_CXml_CDom_CIXmlDocument Documento;
typedef __x_ABI_CWindows_CData_CXml_CDom_CIXmlDocumentIO DocumentoIO;
typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotificationManagerStatics Gerente;
typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotificationFactory Fabrica;
typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotification Notificacao;
typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotifier Notificador;

// Identificadores publicados nos cabeçalhos do Windows, que o Clang não liga em C.
static const GUID ID_DOC = {0xf7f3a506, 0x1e87, 0x42d6, {0xbc, 0xfb, 0xb8, 0xc8, 0x09, 0xfa, 0x54, 0x94}};
static const GUID ID_DOC_IO = {0x6cd0e74e, 0xee65, 0x4489, {0x9e, 0xbf, 0xca, 0x43, 0xe8, 0x7b, 0xa6, 0x37}};
static const GUID ID_FABRICA = {0x04124b20, 0x82c6, 0x4229, {0xb1, 0x09, 0xfd, 0x9e, 0xd4, 0x66, 0x2b, 0x53}};
static const GUID ID_GERENTE = {0x50ac103f, 0xd235, 0x4598, {0xbb, 0xef, 0x98, 0xfe, 0x4d, 0x1a, 0x3a, 0xd4}};

static HRESULT fabrica(const wchar_t *classe, REFIID id, void **out) {
    HSTRING s = NULL;
    HRESULT r = WindowsCreateString(classe, lstrlenW(classe), &s);
    if (SUCCEEDED(r)) r = RoGetActivationFactory(s, id, out);
    WindowsDeleteString(s);
    return r;
}

// Notificação do Windows. Devolve 0 se deu certo, ou o código do erro. Nada é liberado: a
// checagem termina logo depois, e a janela só chama no último aviso, poucas vezes por mês.
int resgate_notificar(const wchar_t *xml) {
    HSTRING classe = NULL, texto = NULL, app = NULL;
    IInspectable *base = NULL;
    Documento *doc = NULL;
    DocumentoIO *io = NULL;
    Gerente *gerente = NULL;
    Fabrica *fab = NULL;
    Notificacao *n = NULL;
    Notificador *quem = NULL;
    HRESULT r = RoInitialize(RO_INIT_MULTITHREADED);
    if (r == RPC_E_CHANGED_MODE) r = S_OK;  // a janela já iniciou o seu
    if (SUCCEEDED(r)) r = WindowsCreateString(RuntimeClass_Windows_Data_Xml_Dom_XmlDocument, lstrlenW(RuntimeClass_Windows_Data_Xml_Dom_XmlDocument), &classe);
    if (SUCCEEDED(r)) r = WindowsCreateString(xml, lstrlenW(xml), &texto);
    if (SUCCEEDED(r)) r = WindowsCreateString(ID_APP, lstrlenW(ID_APP), &app);
    if (SUCCEEDED(r)) r = RoActivateInstance(classe, &base);
    if (SUCCEEDED(r)) r = IInspectable_QueryInterface(base, &ID_DOC, (void **)&doc);
    if (SUCCEEDED(r)) r = IInspectable_QueryInterface(base, &ID_DOC_IO, (void **)&io);
    if (SUCCEEDED(r)) r = io->lpVtbl->LoadXml(io, texto);
    if (SUCCEEDED(r)) r = fabrica(RuntimeClass_Windows_UI_Notifications_ToastNotification, &ID_FABRICA, (void **)&fab);
    if (SUCCEEDED(r)) r = fab->lpVtbl->CreateToastNotification(fab, doc, &n);
    if (SUCCEEDED(r)) r = fabrica(RuntimeClass_Windows_UI_Notifications_ToastNotificationManager, &ID_GERENTE, (void **)&gerente);
    if (SUCCEEDED(r)) r = gerente->lpVtbl->CreateToastNotifierWithId(gerente, app, &quem);
    if (SUCCEEDED(r)) r = quem->lpVtbl->Show(quem, n);
    return FAILED(r) ? r : 0;
}

typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotificationManagerStatics5 Gerente5;
typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotificationManagerForUser DoUsuario;
typedef __x_ABI_CWindows_CUI_CNotifications_CIToastNotificationManagerForUser3 DoUsuario3;
static const GUID ID_GERENTE5 = {0xd6f5f569, 0xd40d, 0x407c, {0x89, 0x89, 0x88, 0xca, 0xb4, 0x2c, 0xfd, 0x14}};
static const GUID ID_USUARIO3 = {0x3efcb176, 0x6cc1, 0x56dc, {0x97, 0x3b, 0x25, 0x1f, 0x7a, 0xac, 0xb1, 0xc5}};

// O Windows 10 não informa o Não perturbe. Lá, conta como desligado.
static int nao_perturbe(void) {
    Gerente5 *g = NULL;
    DoUsuario *u = NULL;
    DoUsuario3 *u3 = NULL;
    enum __x_ABI_CWindows_CUI_CNotifications_CToastNotificationMode modo = ToastNotificationMode_Unrestricted;
    RoInitialize(RO_INIT_SINGLETHREADED);
    HRESULT r = fabrica(RuntimeClass_Windows_UI_Notifications_ToastNotificationManager, &ID_GERENTE5, (void **)&g);
    if (SUCCEEDED(r)) r = g->lpVtbl->GetDefault(g, &u);
    if (SUCCEEDED(r)) r = u->lpVtbl->QueryInterface(u, &ID_USUARIO3, (void **)&u3);
    if (SUCCEEDED(r)) r = u3->lpVtbl->get_NotificationMode(u3, &modo);
    if (u3) u3->lpVtbl->Release(u3);
    if (u) u->lpVtbl->Release(u);
    if (g) g->lpVtbl->Release(g);
    return SUCCEEDED(r) && modo != ToastNotificationMode_Unrestricted;
}

// 0: livre. 1: Não perturbe. 2: tela cheia, apresentação ou tela bloqueada.
int resgate_atencao(void) {
    QUERY_USER_NOTIFICATION_STATE e;
    if (SUCCEEDED(SHQueryUserNotificationState(&e)) && e != QUNS_ACCEPTS_NOTIFICATIONS && e != QUNS_APP) return 2;
    return nao_perturbe();
}
