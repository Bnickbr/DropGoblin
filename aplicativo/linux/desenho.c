// O desenhista do Linux. O Blood desenha com as funções do GDI+, do Windows (gdi.blood). Aqui
// estão as mesmas funções, com os mesmos números, feitas com o Cairo e o Pango. Assim a toca é
// desenhada pelo mesmo código nos dois sistemas.
#include <fontconfig/fontconfig.h>
#include <gdk/gdk.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <stdint.h>
#include <string.h>
#include "ponte.h"

typedef uint64_t Alca;
#define DE(tipo, alca) ((tipo *)(uintptr_t)(alca))
#define PARA(p) ((Alca)(uintptr_t)(p))
enum { CERTO = 0, FALHOU = 1, MAIOR_LADO = 4000 };

typedef struct { cairo_t *c; } Tela;
typedef struct { cairo_pattern_t *cor; } Pincel;
typedef struct { uint32_t cor; float grossura; int tracejada, ponta, ponta_do_traco; } Caneta;
typedef struct { int x, y, l, a; float inicio, volta; } Arco;
typedef struct { Arco arcos[16]; int quantos, fechado; } Caminho;
typedef struct { const char *nome; PangoWeight peso; } Familia;
typedef struct { PangoFontDescription *letra; int riscada; } Fonte;
typedef struct { int opcoes, lado, altura, corte; } Formato;

static void por_cor(cairo_t *c, uint32_t cor) {
    cairo_set_source_rgba(c, (cor >> 16 & 255) / 255.0, (cor >> 8 & 255) / 255.0, (cor & 255) / 255.0, (cor >> 24) / 255.0);
}

// As letras vão com o programa: as do Windows não existem no Linux, e outras teriam outra largura.
int GdiplusStartup(Alca *ficha, const uint64_t *entrada, Alca saida) {
    char *pasta = no_programa("letras");
    FcConfigAppFontAddDir(NULL, (const FcChar8 *)pasta);
    g_free(pasta);
    *ficha = 1;
    return CERTO;
}

static int abrir(cairo_surface_t *s, Alca *g) {
    if (!s || cairo_surface_status(s)) { *g = 0; return FALHOU; }
    Tela *t = g_new0(Tela, 1);
    t->c = cairo_create(s);
    *g = PARA(t);
    return CERTO;
}

int GdipCreateFromHDC(Alca dc, Alca *g) { return abrir(DE(cairo_surface_t, dc), g); }
int GdipGetImageGraphicsContext(Alca img, Alca *g) { return abrir(DE(cairo_surface_t, img), g); }

int GdipDeleteGraphics(Alca g) {
    if (!g) return FALHOU;
    Tela *t = DE(Tela, g);
    cairo_surface_flush(cairo_get_target(t->c));
    cairo_destroy(t->c);
    g_free(t);
    return CERTO;
}

int GdipSetSmoothingMode(Alca g, int modo) { return CERTO; }
int GdipSetTextRenderingHint(Alca g, int modo) { return CERTO; }
int GdipSetInterpolationMode(Alca g, int modo) { return CERTO; }
int GdipSetPixelOffsetMode(Alca g, int modo) { return CERTO; }

int GdipTranslateWorldTransform(Alca g, float x, float y, int ordem) { cairo_translate(DE(Tela, g)->c, x, y); return CERTO; }
int GdipRotateWorldTransform(Alca g, float graus, int ordem) { cairo_rotate(DE(Tela, g)->c, graus * G_PI / 180); return CERTO; }
int GdipResetWorldTransform(Alca g) { cairo_identity_matrix(DE(Tela, g)->c); return CERTO; }

int GdipCreateBitmapFromScan0(int l, int a, int passo, int formato, Alca pontos, Alca *img) {
    cairo_surface_t *s = pontos ? cairo_image_surface_create_for_data(DE(unsigned char, pontos), CAIRO_FORMAT_ARGB32, l, a, passo)
                                : cairo_image_surface_create(CAIRO_FORMAT_ARGB32, l, a);
    *img = 0;
    if (cairo_surface_status(s)) { cairo_surface_destroy(s); return FALHOU; }
    *img = PARA(s);
    return CERTO;
}

// Uma figura enorme não chega a ser aberta: ocuparia memória demais.
static void conferir_tamanho(GdkPixbufLoader *l, int largura, int altura, gpointer grande) {
    if (largura <= MAIOR_LADO && altura <= MAIOR_LADO) return;
    *(int *)grande = 1;
    gdk_pixbuf_loader_set_size(l, 1, 1);
}

int GdipCreateBitmapFromStream(Alca fluxo, Alca *img) {
    int grande = 0;
    gsize n;
    const guchar *dados = g_bytes_get_data(DE(GBytes, fluxo), &n);
    GdkPixbufLoader *l = gdk_pixbuf_loader_new();
    g_signal_connect(l, "size-prepared", G_CALLBACK(conferir_tamanho), &grande);
    gboolean bom = gdk_pixbuf_loader_write(l, dados, n, NULL);
    bom = gdk_pixbuf_loader_close(l, NULL) && bom && !grande;
    GdkPixbuf *p = bom ? gdk_pixbuf_loader_get_pixbuf(l) : NULL;
    cairo_surface_t *s = p ? gdk_cairo_surface_create_from_pixbuf(p, 1, NULL) : NULL;
    g_object_unref(l);
    *img = PARA(s);
    return s ? CERTO : FALHOU;
}

int GdipGetImageWidth(Alca img, uint32_t *l) { *l = cairo_image_surface_get_width(DE(cairo_surface_t, img)); return CERTO; }
int GdipGetImageHeight(Alca img, uint32_t *a) { *a = cairo_image_surface_get_height(DE(cairo_surface_t, img)); return CERTO; }
int GdipDisposeImage(Alca img) { if (img) cairo_surface_destroy(DE(cairo_surface_t, img)); return CERTO; }

int GdipDrawImageRectI(Alca g, Alca img, int x, int y, int l, int a) {
    if (!g || !img || l <= 0 || a <= 0) return FALHOU;
    cairo_t *c = DE(Tela, g)->c;
    cairo_surface_t *s = DE(cairo_surface_t, img);
    int de_l = cairo_image_surface_get_width(s), de_a = cairo_image_surface_get_height(s);
    cairo_save(c);
    cairo_translate(c, x, y);
    cairo_rectangle(c, 0, 0, l, a);
    cairo_clip(c);
    cairo_scale(c, (double)l / de_l, (double)a / de_a);
    cairo_set_source_surface(c, s, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(c), l == de_l && a == de_a ? CAIRO_FILTER_NEAREST : CAIRO_FILTER_BEST);
    // Sem isto, a beirada da figura se misturaria com o vazio em volta dela.
    cairo_pattern_set_extend(cairo_get_source(c), CAIRO_EXTEND_PAD);
    cairo_paint(c);
    cairo_restore(c);
    return CERTO;
}

static int novo_pincel(cairo_pattern_t *cor, Alca *p) {
    Pincel *b = g_new0(Pincel, 1);
    b->cor = cor;
    *p = PARA(b);
    return CERTO;
}

int GdipCreateTexture(Alca img, int repetir, Alca *p) {
    cairo_pattern_t *cor = cairo_pattern_create_for_surface(DE(cairo_surface_t, img));
    cairo_pattern_set_extend(cor, CAIRO_EXTEND_REPEAT);
    return novo_pincel(cor, p);
}

int GdipTranslateTextureTransform(Alca p, float x, float y, int ordem) {
    cairo_matrix_t m;
    cairo_matrix_init_translate(&m, -x, -y);
    cairo_pattern_set_matrix(DE(Pincel, p)->cor, &m);
    return CERTO;
}

int GdipCreateSolidFill(uint32_t cor, Alca *p) {
    return novo_pincel(cairo_pattern_create_rgba((cor >> 16 & 255) / 255.0, (cor >> 8 & 255) / 255.0, (cor & 255) / 255.0, (cor >> 24) / 255.0), p);
}

static void parada(cairo_pattern_t *p, double onde, uint32_t cor) {
    cairo_pattern_add_color_stop_rgba(p, onde, (cor >> 16 & 255) / 255.0, (cor >> 8 & 255) / 255.0, (cor & 255) / 255.0, (cor >> 24) / 255.0);
}

// O programa só usa o degradê de cima para baixo.
int GdipCreateLineBrushFromRectI(const int *area, uint32_t de, uint32_t ate, int modo, int repetir, Alca *p) {
    cairo_pattern_t *cor = cairo_pattern_create_linear(0, area[1], 0, area[1] + area[3]);
    parada(cor, 0, de);
    parada(cor, 1, ate);
    return novo_pincel(cor, p);
}

int GdipDeleteBrush(Alca p) {
    if (!p) return FALHOU;
    cairo_pattern_destroy(DE(Pincel, p)->cor);
    g_free(DE(Pincel, p));
    return CERTO;
}

int GdipCreatePen1(uint32_t cor, float grossura, int unidade, Alca *p) {
    Caneta *n = g_new0(Caneta, 1);
    n->cor = cor;
    n->grossura = grossura;
    *p = PARA(n);
    return CERTO;
}

int GdipSetPenDashStyle(Alca p, int estilo) { DE(Caneta, p)->tracejada = estilo == 1; return CERTO; }
int GdipSetPenLineCap197819(Alca p, int a, int b, int traco) { DE(Caneta, p)->ponta = a == 2; DE(Caneta, p)->ponta_do_traco = traco == 2; return CERTO; }
int GdipDeletePen(Alca p) { g_free(DE(Caneta, p)); return CERTO; }

// No GDI+, o ponto (0, 0) é o meio do primeiro pixel. No Cairo, é o canto dele.
static void comecar_forma(cairo_t *c) { cairo_save(c); cairo_translate(c, 0.5, 0.5); cairo_new_path(c); }

static void passar_caneta(cairo_t *c, Alca p) {
    Caneta *n = DE(Caneta, p);
    double w = n->grossura;
    por_cor(c, n->cor);
    cairo_set_line_width(c, w);
    cairo_set_line_cap(c, (n->tracejada ? n->ponta_do_traco : n->ponta) ? CAIRO_LINE_CAP_ROUND : CAIRO_LINE_CAP_BUTT);
    if (n->tracejada) {
        // A ponta redonda soma meia grossura de cada lado do traço.
        double traco[] = {n->ponta_do_traco ? 2 * w : 3 * w, n->ponta_do_traco ? 2 * w : w};
        cairo_set_dash(c, traco, 2, 0);
    }
    cairo_stroke(c);
    cairo_restore(c);
}

static void encher(cairo_t *c, Alca p) {
    // A cor fica onde estava: só a forma anda meio pixel.
    cairo_translate(c, -0.5, -0.5);
    cairo_set_source(c, DE(Pincel, p)->cor);
    cairo_fill(c);
    cairo_restore(c);
}

int GdipDrawLinesI(Alca g, Alca p, const int *v, int n) {
    cairo_t *c = DE(Tela, g)->c;
    comecar_forma(c);
    for (int i = 0; i < n; i++) cairo_line_to(c, v[2 * i], v[2 * i + 1]);
    passar_caneta(c, p);
    return CERTO;
}

// A curva passa por todos os pontos, com a mesma folga do GDI+.
int GdipDrawCurveI(Alca g, Alca p, const int *v, int n) {
    cairo_t *c = DE(Tela, g)->c;
    const double t = 0.5 / 3;
    comecar_forma(c);
    cairo_move_to(c, v[0], v[1]);
    for (int i = 0; i + 1 < n; i++) {
        const int *a = &v[2 * MAX(i - 1, 0)], *b = &v[2 * i], *d = &v[2 * i + 2], *e = &v[2 * MIN(i + 2, n - 1)];
        cairo_curve_to(c, b[0] + (d[0] - a[0]) * t, b[1] + (d[1] - a[1]) * t, d[0] - (e[0] - b[0]) * t, d[1] - (e[1] - b[1]) * t, d[0], d[1]);
    }
    passar_caneta(c, p);
    return CERTO;
}

int GdipFillPolygonI(Alca g, Alca p, const int *v, int n, int modo) {
    cairo_t *c = DE(Tela, g)->c;
    comecar_forma(c);
    for (int i = 0; i < n; i++) cairo_line_to(c, v[2 * i], v[2 * i + 1]);
    cairo_close_path(c);
    cairo_set_fill_rule(c, modo ? CAIRO_FILL_RULE_WINDING : CAIRO_FILL_RULE_EVEN_ODD);
    encher(c, p);
    return CERTO;
}

int GdipCreatePath(int modo, Alca *c) { *c = PARA(g_new0(Caminho, 1)); return CERTO; }
int GdipDeletePath(Alca c) { g_free(DE(Caminho, c)); return CERTO; }
int GdipClosePathFigure(Alca c) { DE(Caminho, c)->fechado = 1; return CERTO; }

int GdipAddPathArcI(Alca c, int x, int y, int l, int a, float inicio, float volta) {
    Caminho *k = DE(Caminho, c);
    if (k->quantos == G_N_ELEMENTS(k->arcos)) return FALHOU;
    k->arcos[k->quantos++] = (Arco){x, y, l, a, inicio, volta};
    return CERTO;
}

static void seguir(cairo_t *c, Alca alca) {
    Caminho *k = DE(Caminho, alca);
    comecar_forma(c);
    for (int i = 0; i < k->quantos; i++) {
        Arco *r = &k->arcos[i];
        double de = r->inicio * G_PI / 180, ate = (r->inicio + r->volta) * G_PI / 180;
        if (r->l <= 0 || r->a <= 0) { cairo_line_to(c, r->x, r->y); continue; }
        cairo_save(c);
        cairo_translate(c, r->x + r->l / 2.0, r->y + r->a / 2.0);
        cairo_scale(c, r->l / 2.0, r->a / 2.0);
        if (r->volta < 0) cairo_arc_negative(c, 0, 0, 1, de, ate); else cairo_arc(c, 0, 0, 1, de, ate);
        cairo_restore(c);
    }
    if (k->fechado) cairo_close_path(c);
}

int GdipFillPath(Alca g, Alca p, Alca c) { seguir(DE(Tela, g)->c, c); encher(DE(Tela, g)->c, p); return CERTO; }
int GdipDrawPath(Alca g, Alca p, Alca c) { seguir(DE(Tela, g)->c, c); passar_caneta(DE(Tela, g)->c, p); return CERTO; }

// A Selawik foi feita pela Microsoft com as medidas da Segoe UI, e a Pagella tem as da Palatino.
int GdipCreateFontFamilyFromName(const uint16_t *nome, Alca colecao, Alca *f) {
    static const struct { const char *la; Familia aqui; } pares[] = {
        {"Palatino Linotype", {"TeX Gyre Pagella", PANGO_WEIGHT_NORMAL}},
        {"Segoe UI", {"Selawik", PANGO_WEIGHT_NORMAL}},
        {"Segoe UI Semibold", {"Selawik", PANGO_WEIGHT_SEMIBOLD}},
    };
    char *s = de_16(nome);
    *f = 0;
    for (size_t i = 0; i < G_N_ELEMENTS(pares); i++) if (!strcmp(s, pares[i].la)) *f = PARA(&pares[i].aqui);
    g_free(s);
    return *f ? CERTO : FALHOU;
}

int GdipGetGenericFontFamilySansSerif(Alca *f) {
    static const Familia comum = {"Sans", PANGO_WEIGHT_NORMAL};
    *f = PARA(&comum);
    return CERTO;
}

int GdipDeleteFontFamily(Alca f) { return CERTO; }

int GdipCreateFont(Alca familia, float tamanho, int estilo, int unidade, Alca *f) {
    const Familia *m = DE(const Familia, familia);
    Fonte *n = g_new0(Fonte, 1);
    n->letra = pango_font_description_new();
    pango_font_description_set_family_static(n->letra, m->nome);
    pango_font_description_set_weight(n->letra, estilo & 1 ? PANGO_WEIGHT_BOLD : m->peso);
    pango_font_description_set_style(n->letra, estilo & 2 ? PANGO_STYLE_ITALIC : PANGO_STYLE_NORMAL);
    pango_font_description_set_absolute_size(n->letra, tamanho * PANGO_SCALE);
    n->riscada = (estilo & 8) != 0;
    *f = PARA(n);
    return CERTO;
}

int GdipDeleteFont(Alca f) {
    if (!f) return FALHOU;
    pango_font_description_free(DE(Fonte, f)->letra);
    g_free(DE(Fonte, f));
    return CERTO;
}

int GdipStringFormatGetGenericTypographic(Alca *f) {
    static Formato comum;
    *f = PARA(&comum);
    return CERTO;
}

int GdipCloneStringFormat(Alca f, Alca *novo) {
    Formato *n = g_new(Formato, 1);
    *n = *DE(Formato, f);
    *novo = PARA(n);
    return CERTO;
}

int GdipSetStringFormatFlags(Alca f, int v) { DE(Formato, f)->opcoes = v; return CERTO; }
int GdipSetStringFormatAlign(Alca f, int v) { DE(Formato, f)->lado = v; return CERTO; }
int GdipSetStringFormatLineAlign(Alca f, int v) { DE(Formato, f)->altura = v; return CERTO; }
int GdipSetStringFormatTrimming(Alca f, int v) { DE(Formato, f)->corte = v; return CERTO; }
int GdipDeleteStringFormat(Alca f) { g_free(DE(Formato, f)); return CERTO; }

enum { UMA_LINHA = 0x1000 };

static PangoLayout *dispor(cairo_t *c, const uint16_t *s, Alca fonte, const float *area, Alca formato) {
    Fonte *n = DE(Fonte, fonte);
    Formato *f = DE(Formato, formato);
    PangoContext *x = pango_cairo_create_context(c);
    // As letras não se encaixam nos pixels, para a largura ser a mesma em qualquer escala.
    cairo_font_options_t *o = cairo_font_options_create();
    cairo_font_options_set_antialias(o, CAIRO_ANTIALIAS_GRAY);
    cairo_font_options_set_hint_style(o, CAIRO_HINT_STYLE_SLIGHT);
    cairo_font_options_set_hint_metrics(o, CAIRO_HINT_METRICS_OFF);
    pango_cairo_context_set_font_options(x, o);
    cairo_font_options_destroy(o);
    pango_context_set_round_glyph_positions(x, FALSE);
    PangoLayout *l = pango_layout_new(x);
    g_object_unref(x);
    char *t = de_16(s);
    pango_layout_set_text(l, t, -1);
    g_free(t);
    pango_layout_set_font_description(l, n->letra);
    if (n->riscada) {
        PangoAttrList *a = pango_attr_list_new();
        pango_attr_list_insert(a, pango_attr_strikethrough_new(TRUE));
        pango_layout_set_attributes(l, a);
        pango_attr_list_unref(a);
    }
    pango_layout_set_width(l, (int)(area[2] * PANGO_SCALE));
    pango_layout_set_alignment(l, f->lado == 1 ? PANGO_ALIGN_CENTER : f->lado == 2 ? PANGO_ALIGN_RIGHT : PANGO_ALIGN_LEFT);
    pango_layout_set_wrap(l, PANGO_WRAP_WORD_CHAR);
    pango_layout_set_ellipsize(l, PANGO_ELLIPSIZE_END);
    // Em uma linha só, as reticências entram na primeira. Em várias, na última que couber.
    pango_layout_set_height(l, f->opcoes & UMA_LINHA ? -1 : (int)(area[3] * PANGO_SCALE));
    return l;
}

int GdipMeasureString(Alca g, const uint16_t *s, int tamanho, Alca fonte, const float *area, Alca formato, float *caixa, int *letras, int *linhas) {
    PangoRectangle r;
    PangoLayout *l = dispor(DE(Tela, g)->c, s, fonte, area, formato);
    pango_layout_get_extents(l, NULL, &r);
    caixa[0] = area[0] + (float)r.x / PANGO_SCALE;
    caixa[1] = area[1];
    caixa[2] = (float)r.width / PANGO_SCALE;
    caixa[3] = (float)r.height / PANGO_SCALE;
    *linhas = pango_layout_get_line_count(l);
    *letras = 0;
    g_object_unref(l);
    return CERTO;
}

int GdipDrawString(Alca g, const uint16_t *s, int tamanho, Alca fonte, const float *area, Alca formato, Alca pincel) {
    cairo_t *c = DE(Tela, g)->c;
    PangoRectangle r;
    PangoLayout *l = dispor(c, s, fonte, area, formato);
    pango_layout_get_extents(l, NULL, &r);
    double y = area[1];
    if (DE(Formato, formato)->altura == 1) y += (area[3] - (double)r.height / PANGO_SCALE) / 2;
    cairo_save(c);
    cairo_set_source(c, DE(Pincel, pincel)->cor);
    cairo_move_to(c, area[0], round(y));
    pango_cairo_show_layout(c, l);
    cairo_restore(c);
    g_object_unref(l);
    return CERTO;
}

// As figuras ficam em uma pasta ao lado do programa, com o número no começo do nome.
Alca FindResourceW(Alca modulo, Alca numero, Alca tipo) {
    static GBytes *ultima;
    char *arquivo = arquivo_numerado("arte", (int)numero), *dados;
    gsize n;
    gboolean achou = arquivo && g_file_get_contents(arquivo, &dados, &n, NULL);
    g_free(arquivo);
    if (!achou) return 0;
    if (ultima) g_bytes_unref(ultima);
    ultima = g_bytes_new_take(dados, n);
    return PARA(ultima);
}

Alca LoadResource(Alca modulo, Alca r) { return r; }
Alca LockResource(Alca r) { return PARA(g_bytes_get_data(DE(GBytes, r), NULL)); }
uint32_t SizeofResource(Alca modulo, Alca r) { return (uint32_t)g_bytes_get_size(DE(GBytes, r)); }
Alca SHCreateMemStream(const void *dados, uint32_t n) { return PARA(g_bytes_new(dados, n)); }
void IUnknown_AtomicRelease(Alca *fluxo) { if (*fluxo) g_bytes_unref(DE(GBytes, *fluxo)); *fluxo = 0; }

int BitBlt(Alca para, int x, int y, int l, int a, Alca de, int dx, int dy, uint32_t modo) {
    cairo_t *c = cairo_create(DE(cairo_surface_t, para));
    cairo_set_operator(c, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(c, DE(cairo_surface_t, de), x - dx, y - dy);
    cairo_rectangle(c, x, y, l, a);
    cairo_fill(c);
    cairo_destroy(c);
    return 1;
}
