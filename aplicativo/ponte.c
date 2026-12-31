// Ponte com o Windows. Só fica aqui o que o Blood 0.0.28 não faz: responder ao Windows
// de dentro da janela, montar estruturas com ponteiros e usar a API de notificações.
// O que mostrar e quando checar é decidido em Blood.
#define UNICODE
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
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
enum { MSG_ICONE = WM_APP + 1, MSG_MOSTRAR, MSG_SAIR };
// Os mesmos números estão em main.blood.
enum { EV_MOSTRAR = 1, EV_MENU, EV_COMANDO, EV_RELOGIO, EV_CHECOU, EV_SAIR, EV_DOIS_CLIQUES, EV_QUADRO };

// Fila própria: enquanto um menu está aberto, o Windows entrega mensagens direto à
// janela, e elas se perderiam se dependessem da fila dele.
static struct { int evento, dado; } fila[32];
static int primeiro, quantos;
static HWND janela;
static HFONT fonte;
static HANDLE checagem;
static UINT msg_barra_recriada;
static NOTIFYICONDATAW icone;

static void anotar(int evento, int dado) {
    if (quantos == 32) return;
    int i = (primeiro + quantos++) % 32;
    fila[i].evento = evento;
    fila[i].dado = dado;
}

static int escala(int v) { return MulDiv(v, GetDpiForSystem(), 96); }

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case MSG_ICONE:
        if (l == WM_LBUTTONUP) anotar(EV_MOSTRAR, 0);
        if (l == WM_RBUTTONUP) anotar(EV_MENU, 0);
        return 0;
    case MSG_MOSTRAR: anotar(EV_MOSTRAR, 0); return 0;
    case MSG_SAIR: anotar(EV_SAIR, 0); return 0;
    case WM_COMMAND: if (HIWORD(w) == BN_CLICKED) anotar(EV_COMANDO, LOWORD(w)); return 0;
    case WM_TIMER:
        if (w == QUADRO) KillTimer(h, QUADRO);
        anotar(w == QUADRO ? EV_QUADRO : EV_RELOGIO, 0);
        return 0;
    case WM_CLOSE: ShowWindow(h, SW_HIDE); return 0;
    case WM_NOTIFY:
        if (((NMHDR *)l)->code == NM_DBLCLK) anotar(EV_DOIS_CLIQUES, (int)((NMHDR *)l)->idFrom);
        return 0;
    }
    if (m == msg_barra_recriada && icone.cbSize) { Shell_NotifyIconW(NIM_ADD, &icone); return 0; }
    return DefWindowProcW(h, m, w, l);
}

int resgate_criar_janela(int largura, int altura) {
    INITCOMMONCONTROLSEX cc = {sizeof cc, ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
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
    NONCLIENTMETRICSW nc = {sizeof nc};
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nc, &nc, 0);
    fonte = CreateFontIndirectW(&nc.lfMessageFont);
    DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, escala(largura), escala(altura)}, util;
    AdjustWindowRect(&r, estilo, FALSE);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &util, 0);
    int l = r.right - r.left, a = r.bottom - r.top;
    janela = CreateWindowExW(0, CLASSE, NOME, estilo, (util.left + util.right - l) / 2,
                             (util.top + util.bottom - a) / 2, l, a, NULL, NULL, eu, NULL);
    return janela && SetTimer(janela, RELOGIO, 60000, NULL);
}

// tipo: 0 texto, 1 botão, 2 caixa de marcar, 3 lista
int resgate_controle(int tipo, int id, const wchar_t *texto, int x, int y, int l, int a) {
    static const wchar_t *classes[] = {WC_STATICW, WC_BUTTONW, WC_BUTTONW, WC_LISTVIEWW};
    static const DWORD estilos[] = {SS_NOPREFIX, WS_TABSTOP | BS_PUSHBUTTON, WS_TABSTOP | BS_AUTOCHECKBOX,
                                    WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOSORTHEADER};
    HWND h = CreateWindowExW(tipo == 3 ? WS_EX_CLIENTEDGE : 0, classes[tipo], texto, WS_CHILD | WS_VISIBLE | estilos[tipo],
                             escala(x), escala(y), escala(l), escala(a), janela, (HMENU)(INT_PTR)id, NULL, NULL);
    if (!h) return 0;
    SendMessageW(h, WM_SETFONT, (WPARAM)fonte, 0);
    if (tipo == 3) ListView_SetExtendedListViewStyle(h, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    return 1;
}

void resgate_coluna(int id, int indice, const wchar_t *nome, int largura) {
    LVCOLUMNW c = {.mask = LVCF_TEXT | LVCF_WIDTH, .cx = escala(largura), .pszText = (wchar_t *)nome};
    SendMessageW(GetDlgItem(janela, id), LVM_INSERTCOLUMNW, indice, (LPARAM)&c);
}

void resgate_celula(int id, int linha, int coluna, const wchar_t *texto) {
    LVITEMW i = {.mask = LVIF_TEXT, .iItem = linha, .iSubItem = coluna, .pszText = (wchar_t *)texto};
    SendMessageW(GetDlgItem(janela, id), coluna ? LVM_SETITEMW : LVM_INSERTITEMW, 0, (LPARAM)&i);
}

void resgate_limpar(int id) { ListView_DeleteAllItems(GetDlgItem(janela, id)); }

int resgate_selecionada(int id) { return ListView_GetNextItem(GetDlgItem(janela, id), -1, LVNI_SELECTED); }

void resgate_selecionar(int id, int linha) {
    ListView_SetItemState(GetDlgItem(janela, id), linha, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
}

void resgate_texto(int id, const wchar_t *texto) { SetDlgItemTextW(janela, id, texto); }
void resgate_ativar(int id, int sim) { EnableWindow(GetDlgItem(janela, id), sim); }
int resgate_marcada(int id) { return IsDlgButtonChecked(janela, id) == BST_CHECKED; }
void resgate_marcar(int id, int sim) { CheckDlgButton(janela, id, sim ? BST_CHECKED : BST_UNCHECKED); }

void resgate_mostrar(void) {
    ShowWindow(janela, IsIconic(janela) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(janela);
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

// Menu do botão direito. Devolve o número do item escolhido, ou 0.
int resgate_menu(const wchar_t *a, const wchar_t *b, const wchar_t *c) {
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, a);
    AppendMenuW(m, MF_STRING, 2, b);
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 3, c);
    POINT p;
    GetCursorPos(&p);
    SetForegroundWindow(janela);  // sem isto, o menu não fecha ao clicar fora
    int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, janela, NULL);
    DestroyMenu(m);
    return r;
}

// Dorme até algo acontecer. Devolve evento * 65536 + dado.
unsigned resgate_esperar(void) {
    MSG m;
    for (;;) {
        while (!quantos && PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            if (IsDialogMessageW(janela, &m)) continue;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (quantos) {
            unsigned r = (unsigned)fila[primeiro].evento << 16 | (fila[primeiro].dado & 0xFFFF);
            primeiro = (primeiro + 1) % 32;
            quantos--;
            return r;
        }
        DWORD n = checagem ? 1 : 0;
        if (MsgWaitForMultipleObjectsEx(n, &checagem, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE) == WAIT_OBJECT_0 && n) {
            DWORD codigo = 1;
            GetExitCodeProcess(checagem, &codigo);
            CloseHandle(checagem);
            checagem = NULL;
            anotar(EV_CHECOU, codigo ? 1 : 0);
        }
    }
}

// A checagem roda em outro processo: a janela não trava e a memória da consulta é devolvida.
int resgate_iniciar_checagem(void) {
    wchar_t eu[MAX_PATH], linha[MAX_PATH + 32];
    if (checagem || !GetModuleFileNameW(NULL, eu, MAX_PATH)) return 0;
    wsprintfW(linha, L"\"%s\" --check", eu);
    STARTUPINFOW s = {sizeof s};
    PROCESS_INFORMATION p;
    if (!CreateProcessW(eu, linha, NULL, NULL, FALSE, 0, NULL, NULL, &s, &p)) return 0;
    CloseHandle(p.hThread);
    checagem = p.hProcess;
    return 1;
}

void resgate_encerrar(void) {
    Shell_NotifyIconW(NIM_DELETE, &icone);
    DestroyWindow(janela);
}

// Fala com o programa que já está aberto. Devolve 0 se não há nenhum.
int resgate_chamar_aberto(int sair) {
    HWND h = FindWindowW(CLASSE, NULL);
    if (!h) return 0;
    AllowSetForegroundWindow(ASFW_ANY);
    PostMessageW(h, sair ? MSG_SAIR : MSG_MOSTRAR, 0, 0);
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
    if (!GetModuleFileNameW(NULL, eu, MAX_PATH)) return 0;
    wsprintfW(linha, L"\"%s\" --minimized", eu);
    return gravar(CHAVE_INICIO, VALOR_INICIO, linha) == ERROR_SUCCESS;
}

// O Windows só aceita notificações de programas com nome registrado. O endereço
// dropgoblin: é o que o clique na notificação abre. Tudo na conta do usuário.
int resgate_registrar(void) {
    wchar_t eu[MAX_PATH], linha[MAX_PATH + 32];
    if (!GetModuleFileNameW(NULL, eu, MAX_PATH)) return 0;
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

// Notificação do Windows. Devolve 0 se deu certo, ou o código do erro. O programa que
// chama termina logo depois, então não há o que liberar.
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
