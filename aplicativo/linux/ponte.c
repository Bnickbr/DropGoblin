// Ponte com o Linux: as mesmas funções de ../ponte.c, feitas com o GTK 3 e o D-Bus. O que
// mostrar, como desenhar e quando checar é decidido em Blood. A janela só copia para a tela o
// desenho que ele deixou pronto.
#include "ponte.h"
#include <dlfcn.h>
#include <fontconfig/fontconfig.h>
#include <gdk/gdkkeysyms.h>
#include <gio/gdesktopappinfo.h>
#include <gtk/gtk.h>
#include <math.h>
#include <string.h>
#include <unistd.h>
#ifdef GDK_WINDOWING_X11
#include <X11/Xatom.h>
#include <gdk/gdkx.h>
#endif

#define NOME "DropGoblin"
#define ID_APP "io.github.bnickbr.DropGoblin"
#define CAMINHO "/io/github/bnickbr/DropGoblin"
#define ATALHO ID_APP ".desktop"
#define AVISOS "org.freedesktop.Notifications"
#define AVISOS_EM "/org/freedesktop/Notifications"

enum { ROSTOS = 8, ROLO_HORA = 600, ROLO_MINUTO, COMBINAR = 604, CANCELAR, JOGO_ACHADO = 630, FIM_DOS_ACHADOS = 635 };
// Os mesmos números estão em main.blood e em ../ponte.c.
enum { FAREJAR = 105, FALA = 106, OUTRA_ABA = 116 };
enum { EV_MOSTRAR = 1, EV_MENU, EV_COMANDO, EV_RELOGIO, EV_CHECOU, EV_SAIR, EV_ESCONDEU, EV_QUADRO,
       EV_TECLA, EV_RODA, EV_APERTOU, EV_ARRASTOU, EV_APARENCIA, EV_PROCUROU, EV_ESCALA, EV_SOLTOU };
enum { TEXTO, BOTAO, CAIXA, BOTAO_SEM_TAB, CAMPO, ROLO };
// Os números que o Windows dá às teclas, que o Blood conhece.
enum { VK_PRIOR = 33, VK_NEXT, VK_END, VK_HOME, VK_LEFT, VK_UP, VK_RIGHT, VK_DOWN };

typedef struct { int id, tipo, x, y, l, a; char *texto; GtkWidget *w; } Controle;
static Controle controles[160];
static int quantos_controles;

static struct { unsigned evento, dado; } fila[32];
static int primeiro, quantos;
static GtkWidget *janela, *moldura, *area;
static cairo_surface_t *telas[2];
// "fator" é quantos pixels tem um ponto do GTK. "dpi" conta com ele: 96 é 100%.
static int dpi = 96, fator = 1, tematica = -1, minimizada, mexendo, preso;
static int largura_em_pontos, altura_em_pontos, escala_fixa, x_da_roda;
static GPid trabalhos[2];
static GDBusConnection *barramento;

static void anotar(unsigned evento, unsigned dado) {
    // Arrastar gera muitos avisos: só o último interessa.
    if (evento == EV_ARRASTOU && quantos && fila[(primeiro + quantos - 1) % 32].evento == EV_ARRASTOU) quantos--;
    if (quantos == 32) return;
    int i = (primeiro + quantos++) % 32;
    fila[i].evento = evento;
    fila[i].dado = dado;
}

char *de_16(const uint16_t *s) {
    char *r = g_utf16_to_utf8(s, -1, NULL, NULL, NULL);
    return r ? r : g_strdup("");
}

static void para_16(const char *s, uint16_t *texto, int tamanho) {
    glong n = 0;
    gunichar2 *r = s ? g_utf8_to_utf16(s, -1, NULL, &n, NULL) : NULL;
    if (n > tamanho - 1) n = tamanho - 1;
    if (r) memcpy(texto, r, n * sizeof *texto); else n = 0;
    texto[n] = 0;
    g_free(r);
}

// O endereço do programa. Depois de uma atualização, o Linux escreve " (deleted)" no fim.
static const char *onde_estou(void) {
    static char *eu;
    if (eu) return eu;
    eu = g_file_read_link("/proc/self/exe", NULL);
    if (eu && g_str_has_suffix(eu, " (deleted)")) eu[strlen(eu) - 10] = 0;
    return eu ? eu : (eu = g_strdup("dropgoblin"));
}

char *no_programa(const char *nome) {
    char *pasta = g_path_get_dirname(onde_estou()), *r = g_build_filename(pasta, nome, NULL);
    g_free(pasta);
    return r;
}

char *arquivo_numerado(const char *pasta, int numero) {
    char *onde = no_programa(pasta), *comeco = g_strdup_printf("%d-", numero), *r = NULL;
    GDir *d = g_dir_open(onde, 0, NULL);
    for (const char *n; d && !r && (n = g_dir_read_name(d));)
        if (g_str_has_prefix(n, comeco) && !g_str_has_suffix(n, ".svg")) r = g_build_filename(onde, n, NULL);
    if (d) g_dir_close(d);
    g_free(onde);
    g_free(comeco);
    return r;
}

static int escala(int v) { return (int)floor(v * dpi / 96.0 + 0.5); }
// Em pontos do GTK, que com fator 2 têm dois pixels.
static int gtk_de(int v) { return escala(v) / fator; }

static Controle *controle(int id) {
    for (int i = 0; i < quantos_controles; i++) if (controles[i].id == id) return &controles[i];
    return NULL;
}

static Controle *do_widget(GtkWidget *w) {
    for (int i = 0; w && i < quantos_controles; i++) if (controles[i].w == w) return &controles[i];
    return NULL;
}

static Controle *com_teclado(void) { return do_widget(gtk_window_get_focus(GTK_WINDOW(janela))); }
static int placa_aberta(void) { Controle *c = controle(CANCELAR); return c && gtk_widget_get_visible(c->w); }

static void copiar_tela(cairo_t *c, const Controle *k, int acesa, int desvio) {
    if (!telas[acesa]) return;
    cairo_save(c);
    // A sombra do tema passa do tamanho do botão, e sem isto ele cobriria a borda do vizinho.
    if (k) { cairo_rectangle(c, 0, 0, gtk_widget_get_allocated_width(k->w), gtk_widget_get_allocated_height(k->w)); cairo_clip(c); }
    cairo_scale(c, 1.0 / fator, 1.0 / fator);
    cairo_set_source_surface(c, telas[acesa], k ? -gtk_de(k->x) * fator : 0, k ? -gtk_de(k->y) * fator + desvio : 0);
    cairo_paint(c);
    cairo_restore(c);
}

static gboolean pintar_fundo(GtkWidget *w, cairo_t *c, gpointer nada) {
    if (tematica > 0) copiar_tela(c, NULL, 0, 0);
    return FALSE;
}

// Na aparência comum, sem o desenho, o texto é escrito aqui.
static void escrever(GtkWidget *w, cairo_t *c, const Controle *k) {
    GtkStyleContext *e = gtk_widget_get_style_context(w);
    PangoLayout *l = gtk_widget_create_pango_layout(w, k->texto ? k->texto : "");
    int margem = k->tipo == CAIXA ? 22 : k->tipo == TEXTO ? 0 : 3, la = gtk_widget_get_allocated_width(w), al = gtk_widget_get_allocated_height(w), alto;
    pango_layout_set_width(l, MAX(la - margem - 3, 1) * PANGO_SCALE);
    pango_layout_set_height(l, al * PANGO_SCALE);
    pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
    if (k->tipo == BOTAO || k->tipo == BOTAO_SEM_TAB || k->tipo == ROLO) pango_layout_set_alignment(l, PANGO_ALIGN_CENTER);
    pango_layout_get_pixel_size(l, NULL, &alto);
    gtk_render_layout(e, c, margem, k->tipo == TEXTO ? 0 : MAX(al - alto, 0) / 2, l);
    g_object_unref(l);
}

// Os controles continuam sendo do GTK. Aqui só muda a aparência.
static gboolean pintar_controle(GtkWidget *w, cairo_t *c, gpointer nada) {
    Controle *k = do_widget(w);
    if (!k) return FALSE;
    if (tematica <= 0) {
        if (k->tipo != TEXTO) GTK_WIDGET_GET_CLASS(w)->draw(w, c);
        escrever(w, c, k);
        return TRUE;
    }
    if (k->tipo == TEXTO) return TRUE;
    GtkStateFlags e = gtk_widget_get_state_flags(w);
    int aperta = (e & GTK_STATE_FLAG_ACTIVE) != 0;
    int foco = gtk_widget_has_focus(w) && gtk_window_get_focus_visible(GTK_WINDOW(janela));
    copiar_tela(c, k, foco || aperta || (e & GTK_STATE_FLAG_PRELIGHT), aperta);
    return TRUE;
}

// A posição do mouse, em pontos do desenho: x em cima, y embaixo.
static unsigned ponto(GtkWidget *de, double x, double y) {
    int a = 0, b = 0;
    gtk_widget_translate_coordinates(de, area, (int)x, (int)y, &a, &b);
    a = a * fator * 96 / dpi;
    b = b * fator * 96 / dpi;
    return (unsigned)CLAMP(a, 0, 0x7FFF) << 16 | CLAMP(b, 0, 0x7FFF);
}

static gboolean ao_apertar(GtkWidget *w, GdkEventButton *e, gpointer nada) {
    if (e->button != 1 || e->type != GDK_BUTTON_PRESS) return e->type != GDK_BUTTON_PRESS;
    // O rolo é um botão, mas quem cuida do arrasto é a janela.
    if (w != moldura) gtk_widget_grab_focus(w);
    preso = 1;
    anotar(EV_APERTOU, ponto(w, e->x, e->y));
    return TRUE;
}

static gboolean ao_mover(GtkWidget *w, GdkEventMotion *e, gpointer nada) {
    if (preso) anotar(EV_ARRASTOU, ponto(w, e->x, e->y));
    return preso;
}

static gboolean ao_soltar(GtkWidget *w, GdkEventButton *e, gpointer nada) {
    if (e->button != 1 || !preso) return FALSE;
    preso = 0;
    anotar(EV_SOLTOU, ponto(w, e->x, e->y));
    return TRUE;
}

static gboolean ao_rodar(GtkWidget *w, GdkEventScroll *e, gpointer nada) {
    static double roda;
    double x, y;
    if (e->direction == GDK_SCROLL_UP) roda = -1;
    else if (e->direction == GDK_SCROLL_DOWN) roda = 1;
    else if (gdk_event_get_scroll_deltas((GdkEvent *)e, &x, &y)) roda += y;
    int passos = (int)roda;
    roda -= passos;
    unsigned p = ponto(w, e->x, e->y);
    x_da_roda = p >> 16;
    if (passos) anotar(EV_RODA, (p & 0xFFFF) << 16 | (passos & 0xFFFF));
    return TRUE;
}

static void ouvir_mouse(GtkWidget *w) {
    gtk_widget_add_events(w, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_BUTTON1_MOTION_MASK);
    g_signal_connect(w, "button-press-event", G_CALLBACK(ao_apertar), NULL);
    g_signal_connect(w, "motion-notify-event", G_CALLBACK(ao_mover), NULL);
    g_signal_connect(w, "button-release-event", G_CALLBACK(ao_soltar), NULL);
}

static void esconder(void) {
    if (!gtk_widget_get_visible(janela)) return;
    gtk_widget_hide(janela);
    anotar(EV_ESCONDEU, 0);
}

static gboolean ao_fechar(GtkWidget *w, GdkEvent *e, gpointer nada) { esconder(); return TRUE; }

// O Tab anda na ordem em que os controles foram criados, como no Windows.
static void andar(int passo) {
    Controle *k = com_teclado();
    int i = k ? (int)(k - controles) : passo > 0 ? -1 : 0;
    for (int n = 0; n < quantos_controles; n++) {
        i = (i + passo + quantos_controles) % quantos_controles;
        Controle *c = &controles[i];
        if (c->tipo != TEXTO && c->tipo != BOTAO_SEM_TAB && gtk_widget_get_visible(c->w)) { gtk_widget_grab_focus(c->w); return; }
    }
}

static unsigned numero_da_tecla(guint t) {
    switch (t) {
    case GDK_KEY_Page_Up: case GDK_KEY_KP_Page_Up: return VK_PRIOR;
    case GDK_KEY_Page_Down: case GDK_KEY_KP_Page_Down: return VK_NEXT;
    case GDK_KEY_End: case GDK_KEY_KP_End: return VK_END;
    case GDK_KEY_Home: case GDK_KEY_KP_Home: return VK_HOME;
    case GDK_KEY_Left: case GDK_KEY_KP_Left: return VK_LEFT;
    case GDK_KEY_Up: case GDK_KEY_KP_Up: return VK_UP;
    case GDK_KEY_Right: case GDK_KEY_KP_Right: return VK_RIGHT;
    case GDK_KEY_Down: case GDK_KEY_KP_Down: return VK_DOWN;
    }
    if (t >= GDK_KEY_0 && t <= GDK_KEY_9) return '0' + t - GDK_KEY_0;
    if (t >= GDK_KEY_KP_0 && t <= GDK_KEY_KP_9) return '0' + t - GDK_KEY_KP_0;
    return 0;
}

static guint tecla_presa;
static gboolean ao_soltar_tecla(GtkWidget *w, GdkEventKey *e, gpointer nada) { tecla_presa = 0; return FALSE; }

// Setas, Home, End e páginas andam pelas listas. Quem decide para onde é o Blood.
static gboolean ao_teclar(GtkWidget *w, GdkEventKey *e, gpointer nada) {
    Controle *k = com_teclado();
    int repetida = tecla_presa == e->keyval, ctrl = (e->state & GDK_CONTROL_MASK) != 0, campo = k && k->tipo == CAMPO;
    int entra = e->keyval == GDK_KEY_Return || e->keyval == GDK_KEY_KP_Enter, tab = e->keyval == GDK_KEY_Tab || e->keyval == GDK_KEY_ISO_Left_Tab;
    unsigned t = numero_da_tecla(e->keyval), quem = k ? (unsigned)k->id << 16 : 0;
    int vertical = t >= VK_PRIOR && t <= VK_DOWN && t != VK_LEFT && t != VK_RIGHT;
    tecla_presa = e->keyval;
    gtk_window_set_focus_visible(GTK_WINDOW(janela), TRUE);
    if (k) gtk_widget_queue_draw(k->w);
    if (placa_aberta()) {
        int solto = !k || k->tipo == ROLO, achado = k && k->id >= JOGO_ACHADO && k->id < FIM_DOS_ACHADOS;
        if (e->keyval == GDK_KEY_Escape) { anotar(EV_COMANDO, CANCELAR); return TRUE; }
        if (e->keyval == GDK_KEY_F5 || (tab && ctrl)) return TRUE;
        if (entra && solto) { if (!repetida) anotar(EV_COMANDO, COMBINAR); return TRUE; }
        if ((solto && t) || (achado && vertical)) { anotar(EV_TECLA, quem | t); return TRUE; }
        if (!entra) {
            if (tab) { andar(e->keyval == GDK_KEY_Tab && !(e->state & GDK_SHIFT_MASK) ? 1 : -1); return TRUE; }
            // Sem isto, o GTK levaria o foco para o vizinho.
            return !campo && t >= VK_PRIOR && t <= VK_DOWN;
        }
    }
    // Enter aperta o botão em que você está. No campo, é como apertar o botão ao lado dele.
    if (entra && k) {
        if (repetida) return TRUE;
        if (campo) anotar(EV_COMANDO, k->id); else gtk_button_clicked(GTK_BUTTON(k->w));
        return TRUE;
    }
    if (e->keyval == GDK_KEY_Escape) { esconder(); return TRUE; }
    if (e->keyval == GDK_KEY_F5) { anotar(EV_COMANDO, FAREJAR); return TRUE; }
    if (tab && ctrl) { anotar(EV_COMANDO, OUTRA_ABA); return TRUE; }
    if (tab) { andar(e->state & GDK_SHIFT_MASK ? -1 : 1); return TRUE; }
    if (campo) return FALSE;
    if (vertical) { anotar(EV_TECLA, quem | t); return TRUE; }
    return t == VK_LEFT || t == VK_RIGHT;
}

static gboolean ao_mudar_estado(GtkWidget *w, GdkEventWindowState *e, gpointer nada) {
    minimizada = (e->new_window_state & GDK_WINDOW_STATE_ICONIFIED) != 0;
    return FALSE;
}

// A escala do sistema: a da tela e, para quem aumentou, a do tamanho das letras.
static int dpi_do_sistema(void) {
    int letra = -1;
    g_object_get(gtk_settings_get_default(), "gtk-xft-dpi", &letra, NULL);
    double aumento = letra > 0 ? letra / 1024.0 / 96 : 1;
    return (int)(96 * fator * CLAMP(aumento, 1, 3) + 0.5);
}

static void area_util(GdkRectangle *util, GdkRectangle *tudo) {
    GdkDisplay *d = gdk_display_get_default();
    GdkMonitor *m = janela && gtk_widget_get_window(janela) ? gdk_display_get_monitor_at_window(d, gtk_widget_get_window(janela)) : gdk_display_get_primary_monitor(d);
    if (!m) m = gdk_display_get_monitor(d, 0);
    if (!m) { *util = *tudo = (GdkRectangle){0, 0, 1280, 720}; return; }
    gdk_monitor_get_workarea(m, util);
    gdk_monitor_get_geometry(m, tudo);
}

static GtkCssProvider *estilo;

// As cores do campo de escrever e da barra de título. O resto é desenhado em Blood.
static void vestir(void) {
    int letra = MAX(13 * dpi / 96 / fator, 8);
    char *comum = g_strdup_printf("#dropgoblin button, #dropgoblin checkbutton, #dropgoblin entry { min-width: 0; min-height: 0; padding: 0; margin: 0; }"
                                  "#dropgoblin entry { font-size: %dpx; } #menudogoblin, #menudogoblin menuitem { padding: 0; margin: 0; min-height: 0; min-width: 0; }", letra);
    char *toca = tematica > 0 ? g_strdup_printf("@define-color placeholder_text_color #D0B791;"
        "#dropgoblin entry { font-family: Selawik; background: #1D130D; color: #F6E7C8; caret-color: #F6E7C8; border: none; border-radius: 0; box-shadow: none; outline: none; }"
        "#dropgoblin entry selection { background: #7A4A12; color: #FFF3C9; }"
        "#dropgoblin headerbar, #dropgoblin headerbar:backdrop { background: #120E18; color: #F6E7C8; border: none; box-shadow: none; min-height: 34px; padding: 0 6px; }"
        "#dropgoblin headerbar .title { color: #F6E7C8; font-size: 13px; }"
        "#dropgoblin headerbar button { background: none; border: none; box-shadow: none; text-shadow: none; -gtk-icon-shadow: none; color: #F6E7C8; padding: 4px 8px; }"
        "#dropgoblin headerbar button:hover { background: #3C2718; }"
        "#menudogoblin { background: #3C2718; border: 1px solid #2C1B0C; border-radius: 0; }") : g_strdup("");
    char *tudo = g_strconcat(comum, toca, NULL);
    if (!estilo) {
        estilo = gtk_css_provider_new();
        gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(estilo), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 1);
    }
    gtk_css_provider_load_from_data(estilo, tudo, -1, NULL);
    g_free(comum);
    g_free(toca);
    g_free(tudo);
}

// Se a janela não couber na área útil, a escala diminui.
static void medir(int nova) {
    GdkRectangle util, tudo;
    area_util(&util, &tudo);
    int cabe = MAX(util.height - 60, 200) * fator * 96 / altura_em_pontos;
    dpi = MIN(nova, cabe);
    gtk_widget_set_size_request(area, gtk_de(largura_em_pontos), gtk_de(altura_em_pontos));
    vestir();
}

int resgate_mudar_escala(int nova) { medir(nova); return dpi; }

static void ao_mudar_escala(GObject *o, GParamSpec *p, gpointer nada) {
    fator = gtk_widget_get_scale_factor(janela);
    if (!escala_fixa) anotar(EV_ESCALA, dpi_do_sistema());
}

static void ao_mudar_aparencia(GObject *o, GParamSpec *p, gpointer nada) { anotar(EV_APARENCIA, 0); }

static int pedir_nome(void);

int resgate_criar_janela(int largura, int altura, int porcento) {
    largura_em_pontos = largura;
    altura_em_pontos = altura;
    escala_fixa = porcento != 0;
    if (!pedir_nome()) return 0;
    janela = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_widget_set_name(janela, "dropgoblin");
    gtk_window_set_title(GTK_WINDOW(janela), NOME);
    gtk_window_set_resizable(GTK_WINDOW(janela), FALSE);
    gtk_window_set_position(GTK_WINDOW(janela), GTK_WIN_POS_CENTER);
    char *figura = no_programa("icone.png");
    gtk_window_set_default_icon_from_file(figura, NULL);
    g_free(figura);
    GtkWidget *barra = gtk_header_bar_new();
    gtk_header_bar_set_title(GTK_HEADER_BAR(barra), NOME);
    gtk_header_bar_set_has_subtitle(GTK_HEADER_BAR(barra), FALSE);
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(barra), TRUE);
    gtk_header_bar_set_decoration_layout(GTK_HEADER_BAR(barra), ":minimize,close");
    gtk_window_set_titlebar(GTK_WINDOW(janela), barra);
    moldura = gtk_event_box_new();
    area = gtk_fixed_new();
    gtk_container_add(GTK_CONTAINER(moldura), area);
    gtk_container_add(GTK_CONTAINER(janela), moldura);
    fator = gtk_widget_get_scale_factor(janela);
    medir(porcento ? 96 * porcento / 100 : dpi_do_sistema());
    gtk_widget_show_all(barra);
    gtk_widget_show_all(moldura);
    ouvir_mouse(moldura);
    gtk_widget_add_events(moldura, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
    g_signal_connect(moldura, "scroll-event", G_CALLBACK(ao_rodar), NULL);
    g_signal_connect(area, "draw", G_CALLBACK(pintar_fundo), NULL);
    g_signal_connect(janela, "delete-event", G_CALLBACK(ao_fechar), NULL);
    g_signal_connect(janela, "key-press-event", G_CALLBACK(ao_teclar), NULL);
    g_signal_connect(janela, "key-release-event", G_CALLBACK(ao_soltar_tecla), NULL);
    g_signal_connect(janela, "window-state-event", G_CALLBACK(ao_mudar_estado), NULL);
    g_signal_connect(janela, "notify::scale-factor", G_CALLBACK(ao_mudar_escala), NULL);
    g_signal_connect(gtk_settings_get_default(), "notify::gtk-xft-dpi", G_CALLBACK(ao_mudar_escala), NULL);
    g_signal_connect(gtk_settings_get_default(), "notify::gtk-theme-name", G_CALLBACK(ao_mudar_aparencia), NULL);
    return dpi;
}

static gboolean bater_relogio(gpointer nada) { anotar(EV_RELOGIO, 0); return TRUE; }
void resgate_minuto(int ms) { g_timeout_add(ms, bater_relogio, NULL); }

static void ao_clicar(GtkWidget *w, gpointer nada) { Controle *k = do_widget(w); if (k && !mexendo) anotar(EV_COMANDO, k->id); }

static gboolean ao_mudar_foco(GtkWidget *w, GdkEvent *e, gpointer nada) { anotar(EV_APARENCIA, 0); return FALSE; }

int resgate_controle(int tipo, int id) {
    if (quantos_controles == G_N_ELEMENTS(controles)) return 0;
    GtkWidget *w = tipo == TEXTO ? gtk_drawing_area_new() : tipo == CAIXA ? gtk_check_button_new() : tipo == CAMPO ? gtk_entry_new() : gtk_button_new();
    controles[quantos_controles++] = (Controle){id, tipo, 0, 0, 0, 0, NULL, w};
    if (tipo == TEXTO) atk_object_set_role(gtk_widget_get_accessible(w), ATK_ROLE_LABEL);
    if (tipo == CAMPO) { gtk_entry_set_max_length(GTK_ENTRY(w), 300); gtk_entry_set_has_frame(GTK_ENTRY(w), FALSE); gtk_entry_set_width_chars(GTK_ENTRY(w), 1); }
    else g_signal_connect(w, "draw", G_CALLBACK(pintar_controle), NULL);
    if (tipo == CAMPO || tipo == ROLO) {
        g_signal_connect_after(w, "focus-in-event", G_CALLBACK(ao_mudar_foco), NULL);
        g_signal_connect_after(w, "focus-out-event", G_CALLBACK(ao_mudar_foco), NULL);
    }
    if (tipo == ROLO) ouvir_mouse(w);
    else if (tipo != TEXTO && tipo != CAMPO) g_signal_connect(w, "clicked", G_CALLBACK(ao_clicar), NULL);
    gtk_fixed_put(GTK_FIXED(area), w, 0, 0);
    return 1;
}

// Largura 0 esconde.
void resgate_lugar(int id, int x, int y, int l, int a) {
    Controle *k = controle(id);
    if (!k) return;
    if (!l) {
        if (gtk_window_get_focus(GTK_WINDOW(janela)) == k->w) gtk_window_set_focus(GTK_WINDOW(janela), NULL);
        gtk_widget_hide(k->w);
        return;
    }
    k->x = x; k->y = y; k->l = l; k->a = a;
    gtk_widget_set_size_request(k->w, gtk_de(x + l) - gtk_de(x), gtk_de(y + a) - gtk_de(y));
    gtk_fixed_move(GTK_FIXED(area), k->w, gtk_de(x), gtk_de(y));
    gtk_widget_show(k->w);
}

static void avisar_leitor(GtkWidget *w, const char *texto) {
    // Só o ATK mais novo tem este aviso.
    if (g_signal_lookup("announcement", ATK_TYPE_OBJECT)) g_signal_emit_by_name(gtk_widget_get_accessible(w), "announcement", texto);
}

// Só troca o que mudou: o leitor de telas lê de novo cada texto trocado.
void resgate_texto(int id, const uint16_t *texto) {
    Controle *k = controle(id);
    char *s = de_16(texto);
    if (k && k->tipo == CAMPO) gtk_entry_set_text(GTK_ENTRY(k->w), s);
    else if (k && g_strcmp0(k->texto, s)) {
        g_free(k->texto);
        k->texto = g_strdup(s);
        atk_object_set_name(gtk_widget_get_accessible(k->w), s);
        gtk_widget_queue_draw(k->w);
        if (id == FALA) avisar_leitor(k->w, s);
    }
    g_free(s);
}

void resgate_dica(int id, const uint16_t *texto) {
    Controle *k = controle(id);
    char *s = de_16(texto);
    if (k) { gtk_entry_set_placeholder_text(GTK_ENTRY(k->w), s); atk_object_set_name(gtk_widget_get_accessible(k->w), s); }
    g_free(s);
}

void resgate_ler_campo(int id, uint16_t *texto, int tamanho) {
    Controle *k = controle(id);
    para_16(k ? gtk_entry_get_text(GTK_ENTRY(k->w)) : NULL, texto, tamanho);
}

// O que está na área de transferência, só quando a pessoa pede. Sem texto, fica vazio.
void resgate_ler_copiado(uint16_t *texto, int tamanho) {
    char *s = gtk_clipboard_wait_for_text(gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
    para_16(s, texto, tamanho);
    g_free(s);
}

int resgate_x_da_roda(void) { return x_da_roda; }
int resgate_com_foco(int id) { Controle *k = controle(id); return k && gtk_widget_has_focus(k->w); }
int resgate_marcada(int id) { Controle *k = controle(id); return k && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(k->w)); }

void resgate_marcar(int id, int sim) {
    Controle *k = controle(id);
    mexendo = 1;
    if (k) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(k->w), sim != 0);
    mexendo = 0;
}

void resgate_focar(int id) {
    Controle *k = controle(id);
    if (!k || !gtk_widget_get_visible(k->w)) return;
    gtk_window_set_focus_visible(GTK_WINDOW(janela), TRUE);
    gtk_widget_grab_focus(k->w);
    if (k->tipo == CAMPO) gtk_editable_select_region(GTK_EDITABLE(k->w), 0, -1);
}

// Uma opção do GNOME, se ela existir neste computador.
static int opcao(const char *grupo, const char *nome, int sem_ela) {
    GSettingsSchema *s = g_settings_schema_source_lookup(g_settings_schema_source_get_default(), grupo, TRUE);
    int r = sem_ela;
    if (s && g_settings_schema_has_key(s, nome)) {
        GSettings *g = g_settings_new(grupo);
        r = g_settings_get_boolean(g, nome);
        g_object_unref(g);
    }
    if (s) g_settings_schema_unref(s);
    return r;
}

int resgate_alto_contraste(void) {
    char *tema = NULL;
    g_object_get(gtk_settings_get_default(), "gtk-theme-name", &tema, NULL);
    int r = (tema && g_str_has_prefix(tema, "HighContrast")) || opcao("org.gnome.desktop.a11y.interface", "high-contrast", 0);
    g_free(tema);
    return r;
}

// Onde o Blood desenha: 0 é a tela comum, e 1, a dos botões acesos.
uint64_t resgate_tela(int qual) {
    int l = gtk_de(largura_em_pontos) * fator, a = gtk_de(altura_em_pontos) * fator;
    if (telas[qual] && (cairo_image_surface_get_width(telas[qual]) != l || cairo_image_surface_get_height(telas[qual]) != a)) {
        cairo_surface_destroy(telas[qual]);
        telas[qual] = NULL;
    }
    if (!telas[qual]) telas[qual] = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, l, a);
    return (uintptr_t)telas[qual];
}

void resgate_pintar(int sim) {
    if (tematica != sim) { tematica = sim; vestir(); }
    gtk_widget_queue_draw(janela);
}

void resgate_soltar_telas(void) {
    for (int i = 0; i < 2; i++) if (telas[i]) { cairo_surface_destroy(telas[i]); telas[i] = NULL; }
}

static guint32 agora_no_x(void) {
#ifdef GDK_WINDOWING_X11
    GdkWindow *w = gtk_widget_get_window(janela);
    if (w && GDK_IS_X11_WINDOW(w)) return gdk_x11_get_server_time(w);
#endif
    return GDK_CURRENT_TIME;
}

void resgate_mostrar(void) {
    gtk_window_set_focus_on_map(GTK_WINDOW(janela), TRUE);
    gtk_widget_show(janela);
    gtk_window_present_with_time(GTK_WINDOW(janela), agora_no_x());
}

// Abre por cima das outras janelas sem tirar o teclado de quem está digitando.
void resgate_aparecer(void) {
    gtk_window_set_focus_on_map(GTK_WINDOW(janela), FALSE);
    gtk_widget_show(janela);
    gtk_window_set_keep_above(GTK_WINDOW(janela), TRUE);
    gtk_window_set_keep_above(GTK_WINDOW(janela), FALSE);
}

int resgate_visivel(void) { return gtk_widget_get_visible(janela) && !minimizada; }

// Toca um som do programa, sem esperar ele acabar.
void resgate_som(int n) {
    static const char *quem[] = {"pw-play", "paplay", "aplay"};
    char *arquivo = arquivo_numerado("som", n);
    for (size_t i = 0; arquivo && i < G_N_ELEMENTS(quem); i++) {
        char *p = g_find_program_in_path(quem[i]);
        if (!p) continue;
        char *linha[] = {p, arquivo, NULL};
        int foi = g_spawn_async(NULL, linha, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL);
        g_free(p);
        if (foi) break;
    }
    g_free(arquivo);
}

static guint quadro;
static gboolean bater_quadro(gpointer nada) { quadro = 0; anotar(EV_QUADRO, 0); return FALSE; }
void resgate_proximo_quadro(int ms) { if (quadro) g_source_remove(quadro); quadro = g_timeout_add(MAX(ms, 1), bater_quadro, NULL); }

int resgate_pode_animar(void) {
    gboolean sim = TRUE;
    g_object_get(gtk_settings_get_default(), "gtk-enable-animations", &sim, NULL);
    return sim;
}

// ---- O menu do ícone ----
// O Blood monta o menu item a item. No KDE ele abre com o desenho do goblin. O GNOME e outros
// não deixam o programa desenhar o menu: eles mostram os mesmos itens com a aparência deles.
typedef struct { int id, y, altura, parada; char *texto; } Faixa;
static Faixa faixas[8];
static int quantas_faixas, largura_do_menu, escolhida, so_nomes, quer_abrir, escolha_pronta;
static cairo_surface_t *telas_do_menu[2];
static struct { int id, parada; char *texto; } nomes[8];
static int quantos_nomes;
static unsigned versao_do_menu = 1;
static GDBusNodeInfo *moldes;

int resgate_menu_escala(void) { return dpi; }

uint64_t resgate_menu_tela(int qual, int largura, int altura) {
    largura_do_menu = largura;
    if (telas_do_menu[qual]) cairo_surface_destroy(telas_do_menu[qual]);
    telas_do_menu[qual] = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, largura, altura);
    return (uintptr_t)telas_do_menu[qual];
}

void resgate_menu_faixa(int id, const uint16_t *texto, int y, int altura, int parada) {
    if (quantas_faixas == G_N_ELEMENTS(faixas)) return;
    faixas[quantas_faixas++] = (Faixa){id, y, altura, parada, de_16(texto)};
}

void resgate_menu_item(int id, const uint16_t *texto) { resgate_menu_faixa(id, texto, 0, 0, 0); }

static gboolean pintar_faixa(GtkWidget *w, cairo_t *c, gpointer dado) {
    Faixa *f = dado;
    int acesa = (gtk_widget_get_state_flags(w) & GTK_STATE_FLAG_PRELIGHT) && !f->parada && f->id;
    cairo_scale(c, 1.0 / fator, 1.0 / fator);
    cairo_set_source_surface(c, telas_do_menu[acesa], 0, -f->y);
    cairo_paint(c);
    return TRUE;
}

static void ao_escolher(GtkWidget *w, gpointer dado) { escolhida = ((Faixa *)dado)->id; }
static void sair_do_laco(GtkWidget *w, gpointer laco) { g_main_loop_quit(laco); }

static int abrir_desenhado(void) {
    GtkWidget *m = gtk_menu_new();
    gtk_widget_set_name(m, "menudogoblin");
    gtk_menu_set_reserve_toggle_size(GTK_MENU(m), FALSE);
    for (int i = 0; i < quantas_faixas; i++) {
        Faixa *f = &faixas[i];
        GtkWidget *w = f->altura || f->id ? gtk_menu_item_new() : gtk_separator_menu_item_new();
        if (telas_do_menu[0] && f->altura) {
            gtk_widget_set_size_request(w, largura_do_menu / fator, f->altura / fator);
            g_signal_connect(w, "draw", G_CALLBACK(pintar_faixa), f);
        } else if (f->id) gtk_menu_item_set_label(GTK_MENU_ITEM(w), f->texto);
        atk_object_set_name(gtk_widget_get_accessible(w), f->texto);
        gtk_widget_set_sensitive(w, f->id && !f->parada);
        g_signal_connect(w, "activate", G_CALLBACK(ao_escolher), f);
        gtk_menu_shell_append(GTK_MENU_SHELL(m), w);
    }
    gtk_widget_show_all(m);
    GMainLoop *laco = g_main_loop_new(NULL, FALSE);
    g_signal_connect(m, "selection-done", G_CALLBACK(sair_do_laco), laco);
    GdkWindow *raiz = gdk_screen_get_root_window(gdk_screen_get_default());
    GdkRectangle r = {0, 0, 1, 1};
    gdk_device_get_position(gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default())), NULL, &r.x, &r.y);
    escolhida = 0;
    gtk_menu_popup_at_rect(GTK_MENU(m), raiz, &r, GDK_GRAVITY_NORTH_WEST, GDK_GRAVITY_NORTH_WEST, NULL);
    if (gtk_widget_get_visible(m)) g_main_loop_run(laco);
    g_main_loop_unref(laco);
    gtk_widget_destroy(m);
    return escolhida;
}

static void sinal_do_menu(void) {
    if (barramento) g_dbus_connection_emit_signal(barramento, NULL, "/MenuBar", "com.canonical.dbusmenu", "LayoutUpdated", g_variant_new("(ui)", ++versao_do_menu, 0), NULL);
}

static void guardar_nomes(void) {
    int igual = 0, n = 0;
    for (int i = 0; i < quantas_faixas; i++) {
        if (!faixas[i].id) continue;
        if (n < quantos_nomes && !g_strcmp0(nomes[n].texto, faixas[i].texto) && nomes[n].parada == faixas[i].parada) igual++;
        g_free(nomes[n].texto);
        nomes[n].id = faixas[i].id;
        nomes[n].parada = faixas[i].parada;
        nomes[n++].texto = g_strdup(faixas[i].texto);
    }
    if (igual == n && n == quantos_nomes) return;
    quantos_nomes = n;
    sinal_do_menu();
}

int resgate_menu_abrir(int onde) {
    int r = 0;
    guardar_nomes();
    if (escolha_pronta) r = escolha_pronta;
    else if (quer_abrir) r = abrir_desenhado();
    escolha_pronta = quer_abrir = so_nomes = 0;
    for (int i = 0; i < quantas_faixas; i++) g_free(faixas[i].texto);
    quantas_faixas = 0;
    for (int i = 0; i < 2; i++) if (telas_do_menu[i]) { cairo_surface_destroy(telas_do_menu[i]); telas_do_menu[i] = NULL; }
    return r;
}

// Pede ao Blood os itens de agora, sem abrir o menu.
static void renovar_nomes(void) { if (!so_nomes && !escolha_pronta) { so_nomes = 1; anotar(EV_MENU, 0); } }

// ---- O ícone ----
static const char MOLDES[] =
    "<node><interface name='org.kde.StatusNotifierItem'>"
    "<property name='Category' type='s' access='read'/><property name='Id' type='s' access='read'/>"
    "<property name='Title' type='s' access='read'/><property name='Status' type='s' access='read'/>"
    "<property name='WindowId' type='i' access='read'/><property name='IconName' type='s' access='read'/>"
    "<property name='IconPixmap' type='a(iiay)' access='read'/><property name='OverlayIconName' type='s' access='read'/>"
    "<property name='AttentionIconName' type='s' access='read'/><property name='ToolTip' type='(sa(iiay)ss)' access='read'/>"
    "<property name='ItemIsMenu' type='b' access='read'/><property name='Menu' type='o' access='read'/>"
    "<method name='Activate'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
    "<method name='SecondaryActivate'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
    "<method name='ContextMenu'><arg type='i' direction='in'/><arg type='i' direction='in'/></method>"
    "<method name='Scroll'><arg type='i' direction='in'/><arg type='s' direction='in'/></method>"
    "<signal name='NewIcon'/><signal name='NewToolTip'/><signal name='NewTitle'/>"
    "</interface><interface name='com.canonical.dbusmenu'>"
    "<property name='Version' type='u' access='read'/><property name='TextDirection' type='s' access='read'/>"
    "<property name='Status' type='s' access='read'/><property name='IconThemePath' type='as' access='read'/>"
    "<method name='GetLayout'><arg type='i' direction='in'/><arg type='i' direction='in'/><arg type='as' direction='in'/><arg type='u' direction='out'/><arg type='(ia{sv}av)' direction='out'/></method>"
    "<method name='GetGroupProperties'><arg type='ai' direction='in'/><arg type='as' direction='in'/><arg type='a(ia{sv})' direction='out'/></method>"
    "<method name='GetProperty'><arg type='i' direction='in'/><arg type='s' direction='in'/><arg type='v' direction='out'/></method>"
    "<method name='Event'><arg type='i' direction='in'/><arg type='s' direction='in'/><arg type='v' direction='in'/><arg type='u' direction='in'/></method>"
    "<method name='EventGroup'><arg type='a(isvu)' direction='in'/><arg type='ai' direction='out'/></method>"
    "<method name='AboutToShow'><arg type='i' direction='in'/><arg type='b' direction='out'/></method>"
    "<method name='AboutToShowGroup'><arg type='ai' direction='in'/><arg type='ai' direction='out'/><arg type='ai' direction='out'/></method>"
    "<signal name='LayoutUpdated'><arg type='u'/><arg type='i'/></signal>"
    "</interface><interface name='" ID_APP "'>"
    "<method name='Open'><arg type='i' direction='in'/></method><method name='Quit'/>"
    "<method name='Notify'><arg type='s' direction='in'/><arg type='b' direction='out'/></method>"
    "</interface></node>";

static char *dica_do_icone;
static int rosto_de_agora = 1, x_do_icone, y_do_icone;

static int no_kde(void) { const char *d = g_getenv("XDG_CURRENT_DESKTOP"); return d && strstr(d, "KDE"); }

// O ícone vai em pixels, com o vermelho antes do verde e a transparência na frente.
static GVariant *pixels_do_rosto(void) {
    GVariantBuilder b;
    g_variant_builder_init(&b, G_VARIANT_TYPE("a(iiay)"));
    char *arquivo = rosto_de_agora == 1 ? no_programa("icone.png") : arquivo_numerado("rostos", rosto_de_agora);
    static const int lados[] = {22, 32, 48};
    for (size_t k = 0; arquivo && k < G_N_ELEMENTS(lados); k++) {
        GdkPixbuf *p = gdk_pixbuf_new_from_file_at_scale(arquivo, lados[k], lados[k], TRUE, NULL);
        if (!p) break;
        int l = gdk_pixbuf_get_width(p), a = gdk_pixbuf_get_height(p), n = gdk_pixbuf_get_n_channels(p), passo = gdk_pixbuf_get_rowstride(p);
        const guchar *de = gdk_pixbuf_read_pixels(p);
        guchar *para = g_malloc(l * a * 4);
        for (int y = 0; y < a; y++) for (int x = 0; x < l; x++) {
            const guchar *o = de + y * passo + x * n;
            guchar *d = para + (y * l + x) * 4;
            d[0] = n == 4 ? o[3] : 255; d[1] = o[0]; d[2] = o[1]; d[3] = o[2];
        }
        g_variant_builder_add(&b, "(ii@ay)", l, a, g_variant_new_from_data(G_VARIANT_TYPE("ay"), para, l * a * 4, TRUE, g_free, para));
        g_object_unref(p);
    }
    g_free(arquivo);
    return g_variant_builder_end(&b);
}

static GVariant *propriedade(GDBusConnection *c, const char *de, const char *onde, const char *interface, const char *nome, GError **e, gpointer nada) {
#define E(n) (!strcmp(nome, n))
    if (E("Category")) return g_variant_new_string("ApplicationStatus");
    if (E("Id")) return g_variant_new_string("dropgoblin");
    if (E("Title")) return g_variant_new_string(NOME);
    if (E("Version")) return g_variant_new_uint32(3);
    if (E("TextDirection")) return g_variant_new_string("ltr");
    if (E("Status")) return g_variant_new_string(g_str_has_suffix(interface, "dbusmenu") ? "normal" : "Active");
    if (E("IconThemePath")) return g_variant_new_strv(NULL, 0);
    if (E("WindowId")) return g_variant_new_int32(0);
    if (E("IconPixmap")) return pixels_do_rosto();
    if (E("ItemIsMenu")) return g_variant_new_boolean(FALSE);
    if (E("Menu")) return g_variant_new_object_path(no_kde() ? "/NO_DBUSMENU" : "/MenuBar");
    if (E("ToolTip")) return g_variant_new("(sa(iiay)ss)", "", NULL, NOME, dica_do_icone ? dica_do_icone : "");
    return g_variant_new_string("");
#undef E
}

static GVariant *do_item(int id) {
    GVariantBuilder p;
    g_variant_builder_init(&p, G_VARIANT_TYPE("a{sv}"));
    if (!id) g_variant_builder_add(&p, "{sv}", "children-display", g_variant_new_string("submenu"));
    for (int i = 0; i < quantos_nomes; i++) if (nomes[i].id == id) {
        // No menu dos outros, um traço embaixo marcaria a letra seguinte.
        char **partes = g_strsplit(nomes[i].texto, "_", -1), *nome = g_strjoinv("__", partes);
        g_variant_builder_add(&p, "{sv}", "label", g_variant_new_string(nome));
        g_variant_builder_add(&p, "{sv}", "enabled", g_variant_new_boolean(!nomes[i].parada));
        g_strfreev(partes);
        g_free(nome);
    }
    return g_variant_builder_end(&p);
}

static void evento_do_menu(int id, const char *qual) {
    if (strcmp(qual, "clicked")) return;
    for (int i = 0; i < quantos_nomes; i++) if (nomes[i].id == id && !nomes[i].parada) { escolha_pronta = id; anotar(EV_MENU, 0); }
}

static int notificar(const char *xml, int com_clique);

static void metodo(GDBusConnection *c, const char *de, const char *onde, const char *interface, const char *nome, GVariant *v, GDBusMethodInvocation *i, gpointer nada) {
    GVariant *r = NULL;
    if (!strcmp(interface, "org.kde.StatusNotifierItem")) {
        if (strcmp(nome, "Scroll")) g_variant_get(v, "(ii)", &x_do_icone, &y_do_icone);
        if (!strcmp(nome, "Activate")) anotar(EV_MOSTRAR, 0);
        if (!strcmp(nome, "ContextMenu")) { quer_abrir = 1; anotar(EV_MENU, 0); }
    } else if (!strcmp(interface, ID_APP)) {
        int n = 0;
        const char *xml;
        if (!strcmp(nome, "Open")) { g_variant_get(v, "(i)", &n); anotar(EV_MOSTRAR, n); }
        if (!strcmp(nome, "Quit")) anotar(EV_SAIR, 0);
        if (!strcmp(nome, "Notify")) { g_variant_get(v, "(&s)", &xml); r = g_variant_new("(b)", notificar(xml, 1) == 0); }
    } else if (!strcmp(nome, "GetLayout")) {
        GVariantBuilder f;
        int pai;
        g_variant_get_child(v, 0, "i", &pai);
        g_variant_builder_init(&f, G_VARIANT_TYPE("av"));
        for (int k = 0; !pai && k < quantos_nomes; k++)
            g_variant_builder_add(&f, "v", g_variant_new("(i@a{sv}av)", nomes[k].id, do_item(nomes[k].id), NULL));
        r = g_variant_new("(u(i@a{sv}av))", versao_do_menu, pai, do_item(pai), &f);
    } else if (!strcmp(nome, "GetGroupProperties")) {
        GVariantBuilder l;
        GVariantIter *ids;
        int id, algum = 0;
        g_variant_builder_init(&l, G_VARIANT_TYPE("a(ia{sv})"));
        g_variant_get(v, "(aias)", &ids, NULL);
        while (g_variant_iter_next(ids, "i", &id)) { algum = 1; g_variant_builder_add(&l, "(i@a{sv})", id, do_item(id)); }
        for (int k = 0; !algum && k < quantos_nomes; k++) g_variant_builder_add(&l, "(i@a{sv})", nomes[k].id, do_item(nomes[k].id));
        g_variant_iter_free(ids);
        r = g_variant_new("(a(ia{sv}))", &l);
    } else if (!strcmp(nome, "GetProperty")) {
        int id;
        const char *qual;
        g_variant_get(v, "(i&s)", &id, &qual);
        GVariant *p = g_variant_ref_sink(do_item(id)), *x = g_variant_lookup_value(p, qual, NULL);
        r = g_variant_new("(v)", x ? x : g_variant_new_string(""));
        g_variant_unref(p);
    } else if (!strcmp(nome, "Event")) {
        int id;
        const char *qual;
        g_variant_get(v, "(i&svu)", &id, &qual, NULL, NULL);
        evento_do_menu(id, qual);
    } else if (!strcmp(nome, "EventGroup")) {
        GVariantIter *l;
        int id;
        const char *qual;
        g_variant_get(v, "(a(isvu))", &l);
        while (g_variant_iter_next(l, "(i&svu)", &id, &qual, NULL, NULL)) evento_do_menu(id, qual);
        g_variant_iter_free(l);
        r = g_variant_new("(ai)", NULL);
    } else if (!strcmp(nome, "AboutToShow")) { renovar_nomes(); r = g_variant_new("(b)", FALSE); }
    else if (!strcmp(nome, "AboutToShowGroup")) { renovar_nomes(); r = g_variant_new("(aiai)", NULL, NULL); }
    g_dbus_method_invocation_return_value(i, r);
}

static const GDBusInterfaceVTable ATENDER = {metodo, propriedade, NULL, {0}};

static void apresentar_icone(GDBusConnection *c, const char *nome, const char *dono, gpointer nada) {
    g_dbus_connection_call(c, nome, "/StatusNotifierWatcher", nome, "RegisterStatusNotifierItem", g_variant_new("(s)", g_dbus_connection_get_unique_name(c)),
                           NULL, G_DBUS_CALL_FLAGS_NONE, -1, NULL, NULL, NULL);
}

static void sinal_do_icone(const char *qual) {
    if (barramento) g_dbus_connection_emit_signal(barramento, NULL, "/StatusNotifierItem", "org.kde.StatusNotifierItem", qual, NULL, NULL);
}

void resgate_rosto(int n) {
    if (n < 1 || n > ROSTOS || n == rosto_de_agora) return;
    rosto_de_agora = n;
    sinal_do_icone("NewIcon");
}

int resgate_icone(const uint16_t *dica) {
    static guint vigia;
    char *s = de_16(dica);
    int mudou = g_strcmp0(s, dica_do_icone);
    g_free(dica_do_icone);
    dica_do_icone = s;
    if (!barramento) return 0;
    if (!vigia) {
        for (int i = 0; i < 2; i++) g_dbus_connection_register_object(barramento, i ? "/MenuBar" : "/StatusNotifierItem", moldes->interfaces[i], &ATENDER, NULL, NULL, NULL);
        // Se o painel fechar e abrir de novo, o ícone volta.
        vigia = g_bus_watch_name_on_connection(barramento, "org.kde.StatusNotifierWatcher", G_BUS_NAME_WATCHER_FLAGS_NONE, apresentar_icone, NULL, NULL, NULL);
        renovar_nomes();
    } else if (mudou) { sinal_do_icone("NewToolTip"); renovar_nomes(); }
    return 1;
}

// ---- O balão ----
static GtkWidget *balao;
static cairo_surface_t *folha_do_balao;
static GdkPoint lugar_do_balao;
static int bico_do_balao;
static guint fim_do_balao;

void resgate_balao_fechar(void) {
    if (so_nomes && !quer_abrir && !escolha_pronta) return;  // é só o painel perguntando os itens do menu
    if (fim_do_balao) { g_source_remove(fim_do_balao); fim_do_balao = 0; }
    if (balao) { gtk_widget_destroy(balao); balao = NULL; }
}

static gboolean ao_clicar_no_balao(GtkWidget *w, GdkEvent *e, gpointer nada) { resgate_balao_fechar(); return TRUE; }

static gboolean acabar_balao(gpointer nada) {
    int x, y;
    GdkRectangle r;
    fim_do_balao = 0;
    if (!balao) return FALSE;
    gdk_device_get_position(gdk_seat_get_pointer(gdk_display_get_default_seat(gdk_display_get_default())), NULL, &x, &y);
    gtk_window_get_position(GTK_WINDOW(balao), &r.x, &r.y);
    gtk_window_get_size(GTK_WINDOW(balao), &r.width, &r.height);
    // Com o mouse em cima, alguém ainda está lendo.
    if (x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height) { fim_do_balao = g_timeout_add(1000, acabar_balao, NULL); return FALSE; }
    resgate_balao_fechar();
    return FALSE;
}

static gboolean pintar_balao(GtkWidget *w, cairo_t *c, gpointer nada) {
    cairo_scale(c, 1.0 / fator, 1.0 / fator);
    cairo_set_operator(c, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(c, folha_do_balao, 0, 0);
    cairo_paint(c);
    return TRUE;
}

int resgate_balao_escala(void) { return dpi; }

// Prepara um balão deste tamanho e devolve os pontos em que o Blood desenha, ou 0.
void *resgate_balao_tela(int largura, int altura) {
#ifdef GDK_WINDOWING_X11
    if (!GDK_IS_X11_DISPLAY(gdk_display_get_default())) return NULL;  // o Wayland não deixa escolher o lugar
#endif
    GdkRectangle util, tudo;
    area_util(&util, &tudo);
    int l = largura / fator, a = altura / fator, folga = 8, lado = 30 * dpi / 96 / fator;
    // O painel só conta onde o ícone está depois de um clique nele. Antes, vale o canto do relógio.
    int em_cima = util.y > tudo.y, meio = x_do_icone > util.x ? x_do_icone : util.x + util.width - 90;
    int x = CLAMP(meio - l * 3 / 4, util.x + folga, util.x + util.width - l - folga);
    lugar_do_balao = (GdkPoint){x, em_cima ? util.y + 2 : util.y + util.height - a - 2};
    bico_do_balao = CLAMP(meio - x, lado, l - lado) * fator * (em_cima ? -1 : 1);
    if (folha_do_balao) cairo_surface_destroy(folha_do_balao);
    folha_do_balao = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, l * fator, a * fator);
    if (cairo_image_surface_get_stride(folha_do_balao) != largura * 4 || cairo_image_surface_get_height(folha_do_balao) != altura) {
        cairo_surface_destroy(folha_do_balao);
        folha_do_balao = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, largura, altura);
    }
    return cairo_image_surface_get_data(folha_do_balao);
}

int resgate_balao_bico(void) { return bico_do_balao; }

unsigned resgate_cor_do_sistema(int qual) {
    GdkRGBA c = {0};
    GtkStyleContext *e = gtk_widget_get_style_context(janela);
    if (!gtk_style_context_lookup_color(e, qual == 5 ? "theme_base_color" : "theme_text_color", &c)) c.red = c.green = c.blue = qual == 5;
    return 0xFF000000 | (unsigned)(c.red * 255) << 16 | (unsigned)(c.green * 255) << 8 | (unsigned)(c.blue * 255);
}

void resgate_balao_mostrar(const uint16_t *texto, int ms) {
    resgate_balao_fechar();
    cairo_surface_mark_dirty(folha_do_balao);
    balao = gtk_window_new(GTK_WINDOW_POPUP);
    GdkVisual *v = gdk_screen_get_rgba_visual(gtk_widget_get_screen(balao));
    if (v) gtk_widget_set_visual(balao, v);
    char *s = de_16(texto);
    gtk_window_set_title(GTK_WINDOW(balao), s);
    atk_object_set_name(gtk_widget_get_accessible(balao), s);
    atk_object_set_role(gtk_widget_get_accessible(balao), ATK_ROLE_NOTIFICATION);
    gtk_window_set_type_hint(GTK_WINDOW(balao), GDK_WINDOW_TYPE_HINT_NOTIFICATION);
    gtk_window_set_accept_focus(GTK_WINDOW(balao), FALSE);
    gtk_widget_set_app_paintable(balao, TRUE);
    gtk_window_set_default_size(GTK_WINDOW(balao), cairo_image_surface_get_width(folha_do_balao) / fator, cairo_image_surface_get_height(folha_do_balao) / fator);
    gtk_window_move(GTK_WINDOW(balao), lugar_do_balao.x, lugar_do_balao.y);
    gtk_widget_add_events(balao, GDK_BUTTON_RELEASE_MASK | GDK_BUTTON_PRESS_MASK);
    g_signal_connect(balao, "draw", G_CALLBACK(pintar_balao), NULL);
    g_signal_connect(balao, "button-release-event", G_CALLBACK(ao_clicar_no_balao), NULL);
    // Sem transparência na tela, a janelinha é recortada no formato do balão.
    if (!gdk_screen_is_composited(gtk_widget_get_screen(balao)) && fator == 1) {
        cairo_region_t *r = gdk_cairo_region_create_from_surface(folha_do_balao);
        gtk_widget_shape_combine_region(balao, r);
        cairo_region_destroy(r);
    }
    gtk_widget_show(balao);
    avisar_leitor(balao, s);
    g_free(s);
    fim_do_balao = g_timeout_add(ms, acabar_balao, NULL);
}

// ---- Conversa com o sistema ----
static GVariant *perguntar(const char *quem, const char *onde, const char *interface, const char *metodo_dele, GVariant *v, const char *resposta) {
    if (!barramento) { if (v) g_variant_unref(g_variant_ref_sink(v)); return NULL; }
    return g_dbus_connection_call_sync(barramento, quem, onde, interface, metodo_dele, v, resposta ? G_VARIANT_TYPE(resposta) : NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 1500, NULL, NULL);
}

// A setinha que esconde ícones é do Windows.
int resgate_icone_escondido(void) { return 0; }

// Se alguém mexeu no computador nos últimos cinco minutos. Sem saber, conta que sim.
int resgate_tem_gente(void) {
    guint64 ms = 0;
    GVariant *r = perguntar("org.gnome.Mutter.IdleMonitor", "/org/gnome/Mutter/IdleMonitor/Core", "org.gnome.Mutter.IdleMonitor", "GetIdletime", NULL, "(t)");
    if (r) { g_variant_get(r, "(t)", &ms); g_variant_unref(r); return ms < 5 * 60 * 1000; }
#ifdef GDK_WINDOWING_X11
    typedef struct { Window janela; int estado, tipo; unsigned long falta, parado, mascara; } Descanso;
    void *b = GDK_IS_X11_DISPLAY(gdk_display_get_default()) ? dlopen("libXss.so.1", RTLD_LAZY) : NULL;
    Descanso *(*criar)(void) = b ? dlsym(b, "XScreenSaverAllocInfo") : NULL;
    int (*olhar)(Display *, Drawable, Descanso *) = b ? dlsym(b, "XScreenSaverQueryInfo") : NULL;
    Descanso *d = criar && olhar ? criar() : NULL;
    int gente = !d || !olhar(gdk_x11_get_default_xdisplay(), gdk_x11_get_default_root_xwindow(), d) || d->parado < 5 * 60 * 1000;
    if (d) XFree(d);
    return gente;
#else
    return 1;
#endif
}

static int tela_cheia(void) {
    int sim = 0;
#ifdef GDK_WINDOWING_X11
    GdkDisplay *g = gdk_display_get_default();
    if (!GDK_IS_X11_DISPLAY(g)) return 0;
    Display *d = gdk_x11_display_get_xdisplay(g);
    Atom tipo;
    int formato;
    unsigned long n = 0, resto;
    unsigned char *v = NULL;
    gdk_x11_display_error_trap_push(g);
    if (XGetWindowProperty(d, gdk_x11_get_default_root_xwindow(), XInternAtom(d, "_NET_ACTIVE_WINDOW", False), 0, 1, False, XA_WINDOW, &tipo, &formato, &n, &resto, &v) == Success && v && n) {
        Window ativa = *(Window *)v;
        XFree(v);
        v = NULL;
        n = 0;
        if (ativa && XGetWindowProperty(d, ativa, XInternAtom(d, "_NET_WM_STATE", False), 0, 32, False, XA_ATOM, &tipo, &formato, &n, &resto, &v) == Success && v)
            for (unsigned long i = 0; i < n; i++) if (((Atom *)v)[i] == XInternAtom(d, "_NET_WM_STATE_FULLSCREEN", False)) sim = 1;
    }
    if (v) XFree(v);
    gdk_x11_display_error_trap_pop_ignored(g);
#endif
    return sim;
}

static int tela_bloqueada(void) {
    static const char *quem[][2] = {{"org.gnome.ScreenSaver", "/org/gnome/ScreenSaver"}, {"org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver"}};
    gboolean sim = FALSE;
    for (int i = 0; i < 2 && !sim; i++) {
        GVariant *r = perguntar(quem[i][0], quem[i][1], quem[i][0], "GetActive", NULL, "(b)");
        if (r) { g_variant_get(r, "(b)", &sim); g_variant_unref(r); }
    }
    return sim;
}

static int nao_perturbe(void) {
    if (!opcao("org.gnome.desktop.notifications", "show-banners", 1)) return 1;
    // O KDE conta por aqui.
    GVariant *r = perguntar(AVISOS, AVISOS_EM, "org.freedesktop.DBus.Properties", "Get", g_variant_new("(ss)", AVISOS, "Inhibited"), "(v)"), *v = NULL;
    if (!r) return 0;
    g_variant_get(r, "(v)", &v);
    int sim = g_variant_is_of_type(v, G_VARIANT_TYPE_BOOLEAN) && g_variant_get_boolean(v);
    g_variant_unref(v);
    g_variant_unref(r);
    return sim;
}

// 0: livre. 1: Não perturbe. 2: tela cheia ou tela bloqueada.
int resgate_atencao(void) { return tela_cheia() || tela_bloqueada() ? 2 : nao_perturbe(); }

// Dorme até algo acontecer. Devolve o evento na metade de cima e o dado na de baixo.
unsigned long long resgate_esperar(void) {
    while (!quantos) g_main_context_iteration(NULL, TRUE);
    unsigned long long r = (unsigned long long)fila[primeiro].evento << 32 | fila[primeiro].dado;
    primeiro = (primeiro + 1) % 32;
    quantos--;
    return r;
}

static void acabou(GPid p, int estado, gpointer vaga) {
    int qual = GPOINTER_TO_INT(vaga);
    g_spawn_close_pid(p);
    trabalhos[qual] = 0;
    anotar(qual ? EV_PROCUROU : EV_CHECOU, estado ? 1 : 0);
}

int resgate_trabalhar(int qual) {
    static const char *modos[] = {"--check", "--search", "--prices", "--subs"};
    int vaga = qual > 0;
    char *linha[] = {(char *)onde_estou(), (char *)modos[qual], NULL};
    if (trabalhos[vaga] || !g_spawn_async(NULL, linha, NULL, G_SPAWN_DO_NOT_REAP_CHILD, NULL, NULL, &trabalhos[vaga], NULL)) return 0;
    g_child_watch_add(trabalhos[vaga], acabou, GINT_TO_POINTER(vaga));
    return 1;
}

void resgate_encerrar(void) {
    so_nomes = 0;
    resgate_balao_fechar();
    gtk_widget_destroy(janela);
    if (barramento) g_dbus_connection_flush_sync(barramento, NULL, NULL);
}

static void ligar_barramento(void) {
    if (barramento) return;
    barramento = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (barramento) g_dbus_connection_set_exit_on_close(barramento, FALSE);
    moldes = g_dbus_node_info_new_for_xml(MOLDES, NULL);
}

static int tem_outro(void) {
    gboolean tem = FALSE;
    GVariant *r = perguntar("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameHasOwner", g_variant_new("(s)", ID_APP), "(b)");
    if (r) { g_variant_get(r, "(b)", &tem); g_variant_unref(r); }
    return tem;
}

// Fala com o programa que já está aberto. 0: mostrar. 1: as promoções. 2: sair. 3: as assinaturas.
int resgate_chamar_aberto(int pedido) {
    ligar_barramento();
    if (!tem_outro()) return 0;
    GVariant *r = perguntar(ID_APP, CAMINHO, ID_APP, pedido == 2 ? "Quit" : "Open", pedido == 2 ? NULL : g_variant_new("(i)", pedido), NULL);
    if (r) g_variant_unref(r);
    for (int i = 0; pedido == 2 && i < 50 && tem_outro(); i++) g_usleep(100000);
    return 1;
}

// O nome no D-Bus é de um programa só: é assim que o segundo sabe que já há um aberto.
static int pedir_nome(void) {
    // No Wayland, só pela camada do X11 a janela pode abrir por cima e o balão escolher o lugar.
    gdk_set_allowed_backends("x11,*");
    g_set_prgname(ID_APP);
    g_set_application_name(NOME);
    // As letras vão com o programa: as do Windows não existem no Linux, e outras teriam outra
    // largura. Isto vem antes do GTK, que só olha a lista de letras uma vez.
    char *letras = no_programa("letras");
    FcConfigAppFontAddDir(NULL, (const FcChar8 *)letras);
    g_free(letras);
    if (!gtk_init_check(NULL, NULL)) return 0;
    ligar_barramento();
    if (!barramento) return 1;
    guint32 virou = 1;
    g_dbus_connection_register_object(barramento, CAMINHO, moldes->interfaces[2], &ATENDER, NULL, NULL, NULL);
    GVariant *r = perguntar("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "RequestName", g_variant_new("(su)", ID_APP, 4), "(u)");
    if (r) { g_variant_get(r, "(u)", &virou); g_variant_unref(r); }
    return virou == 1 || virou == 4;
}

// ---- Iniciar com o computador ----
static char *atalho_da_pessoa(void) { return g_build_filename(g_get_user_config_dir(), "autostart", ATALHO, NULL); }

int resgate_inicia_com_windows(void) {
    char *meu = atalho_da_pessoa(), *geral = g_build_filename("/etc/xdg/autostart", ATALHO, NULL);
    GKeyFile *k = g_key_file_new();
    // O da pessoa vale mais que o que veio com a instalação.
    int achou = g_key_file_load_from_file(k, meu, 0, NULL) || g_key_file_load_from_file(k, geral, 0, NULL);
    int sim = achou && !g_key_file_get_boolean(k, "Desktop Entry", "Hidden", NULL);
    g_key_file_free(k);
    g_free(meu);
    g_free(geral);
    return sim;
}

int resgate_iniciar_com_windows(int sim) {
    char *meu = atalho_da_pessoa(), *pasta = g_path_get_dirname(meu);
    // Em um atalho, estes sinais teriam outro sentido.
    char *linha = strpbrk(onde_estou(), "\"`$\\%\n") ? NULL : g_strdup_printf("\"%s\" --minimized", onde_estou());
    char *texto = g_strdup_printf("[Desktop Entry]\nType=Application\nName=" NOME "\nIcon=dropgoblin\nExec=%s\nHidden=%s\n", linha ? linha : "dropgoblin --minimized", sim ? "false" : "true");
    int foi = g_mkdir_with_parents(pasta, 0700) == 0 && g_file_set_contents(meu, texto, -1, NULL);
    g_free(meu);
    g_free(pasta);
    g_free(linha);
    g_free(texto);
    return foi;
}

// No Linux, quem registra o programa é o instalador.
int resgate_registrar(void) { return 1; }

int resgate_abrir_link(const uint16_t *link) {
    char *s = de_16(link);
    int foi = g_app_info_launch_default_for_uri(s, NULL, NULL);
    g_free(s);
    return foi;
}

// ---- Notificações ----
// O Blood escreve o aviso no formato do Windows. Daqui saem o título, o texto, o que abrir no
// clique e se é para fazer barulho.
typedef struct { char *textos[2], *abre; int n, mudo, no_texto; } Recado;

static void ao_abrir_marca(GMarkupParseContext *x, const char *nome, const char **chaves, const char **valores, gpointer dado, GError **e) {
    Recado *r = dado;
    r->no_texto = !strcmp(nome, "text");
    for (int i = 0; chaves[i]; i++) {
        if (!strcmp(chaves[i], "launch") && !r->abre) r->abre = g_strdup(valores[i]);
        if (!strcmp(chaves[i], "silent")) r->mudo = !strcmp(valores[i], "true");
    }
}

static void ao_fechar_marca(GMarkupParseContext *x, const char *nome, gpointer dado, GError **e) { ((Recado *)dado)->no_texto = 0; }

static void ao_ler_texto(GMarkupParseContext *x, const char *s, gsize n, gpointer dado, GError **e) {
    Recado *r = dado;
    if (r->no_texto && r->n < 2) r->textos[r->n++] = g_strndup(s, n);
}

static GHashTable *esperando_clique;

static void ao_clicar_no_aviso(GDBusConnection *c, const char *de, const char *onde, const char *interface, const char *sinal, GVariant *v, gpointer nada) {
    guint32 id;
    const char *acao;
    if (!g_variant_is_of_type(v, G_VARIANT_TYPE("(us)"))) return;
    g_variant_get(v, "(u&s)", &id, &acao);
    const char *abre = g_hash_table_lookup(esperando_clique, GUINT_TO_POINTER(id));
    if (!abre) return;
    anotar(EV_MOSTRAR, g_str_has_suffix(abre, ":deals") ? 1 : g_str_has_suffix(abre, ":subs") ? 3 : 0);
    g_hash_table_remove(esperando_clique, GUINT_TO_POINTER(id));
}

static int notificar(const char *xml, int com_clique) {
    static const GMarkupParser ler = {ao_abrir_marca, ao_fechar_marca, ao_ler_texto, NULL, NULL};
    Recado r = {0};
    GMarkupParseContext *x = g_markup_parse_context_new(&ler, 0, &r, NULL);
    int bom = g_markup_parse_context_parse(x, xml, -1, NULL) && r.n > 0;
    g_markup_parse_context_free(x);
    if (bom) {
        GVariantBuilder acoes, dicas;
        g_variant_builder_init(&acoes, G_VARIANT_TYPE("as"));
        if (com_clique) { g_variant_builder_add(&acoes, "s", "default"); g_variant_builder_add(&acoes, "s", NOME); }
        g_variant_builder_init(&dicas, G_VARIANT_TYPE("a{sv}"));
        g_variant_builder_add(&dicas, "{sv}", "desktop-entry", g_variant_new_string(ID_APP));
        if (r.mudo) g_variant_builder_add(&dicas, "{sv}", "suppress-sound", g_variant_new_boolean(TRUE));
        // Aqui "&" e "<" teriam outro sentido.
        char *corpo = g_markup_escape_text(r.textos[1] ? r.textos[1] : "", -1), *figura = no_programa("icone.png");
        GVariant *v = !barramento ? NULL : g_dbus_connection_call_sync(barramento, AVISOS, AVISOS_EM, AVISOS, "Notify",
            g_variant_new("(susssasa{sv}i)", NOME, 0, figura, r.textos[0], corpo, &acoes, &dicas, -1), G_VARIANT_TYPE("(u)"), G_DBUS_CALL_FLAGS_NONE, 5000, NULL, NULL);
        bom = v != NULL;
        if (v && com_clique) {
            guint32 id;
            if (!esperando_clique) {
                esperando_clique = g_hash_table_new_full(NULL, NULL, NULL, g_free);
                g_dbus_connection_signal_subscribe(barramento, AVISOS, AVISOS, "ActionInvoked", AVISOS_EM, NULL, G_DBUS_SIGNAL_FLAGS_NONE, ao_clicar_no_aviso, NULL, NULL);
            }
            g_variant_get(v, "(u)", &id);
            g_hash_table_insert(esperando_clique, GUINT_TO_POINTER(id), g_strdup(r.abre));
        }
        if (v) g_variant_unref(v);
        g_free(corpo);
        g_free(figura);
    }
    g_free(r.textos[0]);
    g_free(r.textos[1]);
    g_free(r.abre);
    return bom ? 0 : 1;
}

// A ronda roda em outro processo, que acaba logo. Quem mostra o aviso é o programa aberto, para o
// clique ter quem atenda.
int resgate_notificar(const uint16_t *xml) {
    char *s = de_16(xml);
    gboolean foi = FALSE;
    ligar_barramento();
    if (janela) { int r = notificar(s, 1); g_free(s); return r; }
    GVariant *v = tem_outro() ? g_dbus_connection_call_sync(barramento, ID_APP, CAMINHO, ID_APP, "Notify", g_variant_new("(s)", s), G_VARIANT_TYPE("(b)"), G_DBUS_CALL_FLAGS_NONE, 8000, NULL, NULL) : NULL;
    if (v) { g_variant_get(v, "(b)", &foi); g_variant_unref(v); }
    int r = foi ? 0 : notificar(s, 0);
    g_free(s);
    return r;
}
