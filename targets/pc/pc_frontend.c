/* SPDX-License-Identifier: GPL-3.0-or-later
 * Launcher and local achievements by Cappuccin0PT.
 * Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
 * Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
 * One SDL window from ROM selection to play. Preparation is a hidden worker;
 * no second player is launched. The pre-play background is a silent video loop.
 */
#define SDL_MAIN_HANDLED
#define COBJMACROS
#include <SDL.h>
#include <windows.h>
#include <commdlg.h>
#include <wincodec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "pc_frontend.h"
#include "pc_window.h"
#include "pc_controls.h"
#include "pc_audio.h"
#include "pc_menu.h"
#include "pc_achievements_game.h"
#include "pc_qa.h"

#define PATHN 2048
#define TEXTS 512
#define WHITE 0xf6f5f8u
#define MUTED 0x92909bu
#define PINK 0xff0063u
enum { HOME, ACHIEVEMENTS, OPTIONS, ABOUT, TELEPORTS };
enum { HIT_PLAY=1, HIT_OPTIONS, HIT_ACHIEVEMENTS, HIT_ABOUT, HIT_EXIT,
       HIT_PT, HIT_EN, HIT_BACK, HIT_PREV, HIT_NEXT, HIT_QA,
       HIT_QA_GROUP=20, HIT_QA_DIFFICULTY=30, HIT_CATEGORY=100, HIT_SETTING=200, HIT_QA_GO=500 };
typedef struct Hit { SDL_Rect r; int id; } Hit;
typedef struct Text { char value[700]; int size, wrap, w, h; SDL_Texture *texture; } Text;
static int enabled, active, started, ready, model_ready, lang, page, chosen;
static int width=1280, height=720, ach_page, option_menu=-1, option_scroll, stack[16], depth;
static int option_cursor, option_column;
static int assisted_test;
int pc_frontend_assisted_test(void) {return assisted_test;}
static int qa_group,qa_page,qa_cursor,qa_pending=-1;
static unsigned qa_difficulty;
static char qa_status[240];
int pc_frontend_take_qa_jump(unsigned *d){int n=qa_pending;qa_pending=-1;if(d)*d=qa_difficulty;return n;}
void pc_frontend_qa_status(const char *s){snprintf(qa_status,sizeof(qa_status),"%s",s?s:"");}
static int qa_rows(int rows[64])
{
 size_t n;int count=0;const PcQaDestination *d=pc_qa_destinations(&n);
 for(size_t i=0;i<n;i++)if(d[i].group==(unsigned)qa_group&&count<64)rows[count++]=(int)i;
 return count;
}
static unsigned pending_actions;
static Hit hits[96]; static int nhits, hover;
static Text texts[TEXTS]; static unsigned next_text;
static SDL_Renderer *owner;
static SDL_Texture *wallpaper, *logo, *video, *game_image, *icons[128][2];
static SDL_Texture *side_art;
static int side_overlay, side_art_tried, wide_background;
static int video_index=-1, game_w, game_h;
static uint64_t video_at;
static uint64_t notice_until;
static unsigned notice_index;
static Uint8 *notice_pcm; /* Process-owned: the audio callback retains this. */
static IWICImagingFactory *wic;
static PcAchievements *profile;
static PcAchievements preview_profile;
static const PcAchievementDef *definitions;
static size_t definition_count;
static wchar_t program[PATHN], data_folder[PATHN], cache_folder[PATHN], work_folder[PATHN];
static wchar_t config_file[PATHN], achievement_file[PATHN], ui_file[PATHN];
static wchar_t rom_file[PATHN], dll_file[PATHN], selected_rom[PATHN], prepare_log[PATHN];
static HANDLE worker, worker_job;
static int preparing, prepare_failed;
static char status[400];
static const char *preview_shot, *auto_select;

static const char *const pt_titles[] = {
 "Chefe: Block 888","Chefe: Intercom","Chefe: MTS","Chefe: Bion Mart","Chefe: Roof-Top","Chefe: Police HQ",
 "Chefe: Ice Factory","Chefe: Reformatory","Chefe: Sanophix PU","Chefe: Central Park","Chefe: Green Cross","Chefe: The Docks",
 "Chefe: Golden Of Seas","Chefe: Deep Storage","Chefe: Aquaworld","Chefe: Blue Bar","Chefe: Powder-Zone","Chefe: Bhopal B-2",
 "Chefe: Juvenium","Chefe: Sky Spa","Chefe: Digniti KTV","Chefe: The Vault","Chefe: Sanophix Labs","Chefe: The Solarium",
 "Rota: Mid-Levels","Rota: Low Levels","Rota: Underground","Rota: Skyline","Rota: Royale A","Rota: Funiculus",
 "Concluir: Fácil","Concluir: Difícil","Concluir: Muito Difícil","Concluir: Paprium",
 "Concluir Block 888","Recrutar L.Ektra","Recrutar Ba Ba","O primeiro trono",
 "Segredo: Porta das escadas","Segredo: Loja de descontos","Segredo: Escada do terraço","Segredo: Esconderijo da polícia",
 "Segredo: Para lá do muro","Segredo: Sob o vidro","Segredo: Ala escondida","Segredo: Entrada VIP",
 "Segredo: Ruas da nostalgia","Segredo: Deserto esquecido","Deixa o sax tocar","Desbloquear Spinal","Desbloquear Rondo: Arena"
};
static const char *words(const char *pt, const char *en) { return lang ? en : pt; }
static void wide(const char *s, wchar_t *out, int n) { MultiByteToWideChar(CP_UTF8,0,s,-1,out,n); }
static void utf8(const wchar_t *s, char *out, int n) { WideCharToMultiByte(CP_UTF8,0,s,-1,out,n,NULL,NULL); }
static void path(wchar_t *out, const wchar_t *a, const wchar_t *b) { _snwprintf(out,PATHN-1,L"%ls\\%ls",a,b);out[PATHN-1]=0; }
static int exists(const wchar_t *s) { DWORD a=GetFileAttributesW(s);return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY); }
static void load_notice_sound(void)
{
 wchar_t file[PATHN];char name[PATHN*3];SDL_AudioSpec spec;Uint32 bytes;
 path(file,program,L"ui\\achievement-unlock.wav");utf8(file,name,sizeof(name));
 if(!SDL_LoadWAV(name,&spec,&notice_pcm,&bytes))return;
 if(spec.freq!=PC_AUDIO_RATE||spec.channels!=2||spec.format!=AUDIO_S16SYS||bytes%4||
    pc_audio_set_notification((const int16_t*)notice_pcm,bytes/4)) {
  SDL_FreeWAV(notice_pcm);notice_pcm=NULL;return;
 }
 printf("Achievement notification sound: %u stereo pairs\n",(unsigned)(bytes/4));
}
static int x(int v) { return (int)((long long)v*width/1920); }
static int y(int v) { return (int)((long long)v*height/1080); }
static SDL_Rect rect(int a,int b,int c,int d) { SDL_Rect r={x(a),y(b),x(c),y(d)};return r; }
static void color(unsigned c,int alpha) { SDL_SetRenderDrawColor(owner,(c>>16)&255,(c>>8)&255,c&255,alpha); }
static void fill(int a,int b,int c,int d,unsigned rgb,int alpha) { SDL_Rect r=rect(a,b,c,d);color(rgb,alpha);SDL_RenderFillRect(owner,&r); }
static void hit(int a,int b,int c,int d,int id) { if(nhits<96) { hits[nhits].r=rect(a,b,c,d);hits[nhits++].id=id; } }

static SDL_Texture *load_image(const wchar_t *file)
{
 IWICBitmapDecoder *decoder=NULL; IWICBitmapFrameDecode *frame=NULL; IWICFormatConverter *convert=NULL;
 UINT w=0,h=0;uint32_t *pixels=NULL;SDL_Texture *texture=NULL;
 if(!wic) {
  CoInitializeEx(NULL,COINIT_MULTITHREADED);
  CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void**)&wic);
 }
 if(!wic || FAILED(IWICImagingFactory_CreateDecoderFromFilename(wic,file,NULL,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder)))goto done;
 if(FAILED(IWICBitmapDecoder_GetFrame(decoder,0,&frame)))goto done;
 if(FAILED(IWICImagingFactory_CreateFormatConverter(wic,&convert)))goto done;
 if(FAILED(IWICFormatConverter_Initialize(convert,(IWICBitmapSource*)frame,&GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom)))goto done;
 IWICFormatConverter_GetSize(convert,&w,&h);
 if(!w||!h||w>8192||h>8192)goto done;
 pixels=(uint32_t*)malloc((size_t)w*h*4);
 if(!pixels||FAILED(IWICFormatConverter_CopyPixels(convert,NULL,w*4,w*h*4,(BYTE*)pixels)))goto done;
 texture=SDL_CreateTexture(owner,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,w,h);
 if(texture) { SDL_UpdateTexture(texture,NULL,pixels,w*4);SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND); }
done:
 free(pixels);if(convert)IWICFormatConverter_Release(convert);if(frame)IWICBitmapFrameDecode_Release(frame);if(decoder)IWICBitmapDecoder_Release(decoder);
 return texture;
}
static Text *text_image(const char *value,int size,int wrap)
{
 unsigned i;HDC dc;HFONT font,oldfont;BITMAPINFO info;HBITMAP bitmap,oldbitmap;RECT box;
 wchar_t content[900];uint32_t *pixels;int pixel_size=y(size), pixel_wrap=x(wrap);
 if(pixel_size<10)pixel_size=10;
 for(i=0;i<TEXTS;i++)if(texts[i].texture&&texts[i].size==pixel_size&&texts[i].wrap==pixel_wrap&&!strcmp(texts[i].value,value))return &texts[i];
 Text *t=&texts[next_text++%TEXTS];if(t->texture)SDL_DestroyTexture(t->texture);memset(t,0,sizeof(*t));
 snprintf(t->value,sizeof(t->value),"%s",value);t->size=pixel_size;t->wrap=pixel_wrap;
 wide(value,content,900);dc=CreateCompatibleDC(NULL);
 font=CreateFontW(-pixel_size,0,0,0,size>=40?FW_SEMIBOLD:FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Bahnschrift");
 oldfont=(HFONT)SelectObject(dc,font);
 box=(RECT){0,0,pixel_wrap>0?pixel_wrap:width,0};
 UINT flags=DT_NOPREFIX|(wrap>0?DT_WORDBREAK:DT_SINGLELINE);
 DrawTextW(dc,content,-1,&box,flags|DT_CALCRECT);
 t->w=box.right+3;t->h=box.bottom+3;if(t->w<1)t->w=1;if(t->h<1)t->h=1;
 memset(&info,0,sizeof(info));info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=t->w;info.bmiHeader.biHeight=-t->h;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
 bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0);oldbitmap=(HBITMAP)SelectObject(dc,bitmap);
 memset(pixels,0,(size_t)t->w*t->h*4);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
 box=(RECT){0,0,t->w,t->h};DrawTextW(dc,content,-1,&box,flags);
 for(i=0;i<(unsigned)t->w*t->h;i++) { unsigned a=pixels[i]&255;pixels[i]=(a<<24)|0xffffffu; }
 t->texture=SDL_CreateTexture(owner,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,t->w,t->h);
 if(t->texture) {SDL_UpdateTexture(t->texture,NULL,pixels,t->w*4);SDL_SetTextureBlendMode(t->texture,SDL_BLENDMODE_BLEND);}
 SelectObject(dc,oldbitmap);DeleteObject(bitmap);SelectObject(dc,oldfont);DeleteObject(font);DeleteDC(dc);return t;
}
static void label(int a,int b,const char *s,int size,unsigned c,int wrap)
{
 Text *t=text_image(s,size,wrap);SDL_Rect r={x(a),y(b),t->w,t->h};
 if(t->texture) {SDL_SetTextureColorMod(t->texture,(c>>16)&255,(c>>8)&255,c&255);SDL_RenderCopy(owner,t->texture,NULL,&r);}
}
static void image(SDL_Texture *t,int a,int b,int c,int d) { SDL_Rect r=rect(a,b,c,d);if(t)SDL_RenderCopy(owner,t,NULL,&r); }
static void save_preferences(void)
{
 wchar_t temporary[PATHN];_snwprintf(temporary,PATHN-1,L"%ls.tmp",ui_file);
 FILE *f=_wfopen(temporary,L"wb");if(!f)return;
 fprintf(f,"language=%s\nside_overlay=%s\nachievement_test=%s\nwidescreen=%s\n",lang?"en":"pt",side_overlay?"on":"off",assisted_test?"on":"off",wide_background?"on":"off");fclose(f);MoveFileExW(temporary,ui_file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
int pc_frontend_side_overlay(void) {return side_overlay;}
int pc_frontend_widescreen(void) {return wide_background;}
void pc_frontend_toggle_widescreen(void){wide_background=!wide_background;save_preferences();}
void pc_frontend_toggle_side_overlay(void)
{
 if(!enabled)return;
 side_overlay=!side_overlay;save_preferences();
}
void pc_frontend_draw_sides(void *renderer,int w,int h,int game_x,int game_width,int top)
{
 if(wide_background||!enabled||!started||active||!side_overlay||pc_controls_screen_open()||pc_menu_page_open())return;
 owner=(SDL_Renderer*)renderer;
 if(!side_art_tried) {wchar_t file[PATHN];path(file,program,L"ui\\side-overlay.png");side_art=load_image(file);side_art_tried=1;}
 if(!side_art||h<=top)return;
 int iw,ih;SDL_QueryTexture(side_art,NULL,NULL,&iw,&ih);
 /* Use only the reference's art strips. Its grey frame, CRT picture and
    central effects never enter the rendered overlay or the game rectangle. */
 SDL_Rect source={0,0,iw*239/1920,ih},dest={0,top,game_x,h-top};
 if(dest.w>0)SDL_RenderCopy(owner,side_art,&source,&dest);
 source.x=iw*1677/1920;source.w=iw-source.x;
 dest.x=game_x+game_width;dest.w=w-dest.x;
 if(dest.w>0)SDL_RenderCopy(owner,side_art,&source,&dest);
}
static void button(int id,int a,int b,const char *name,int selected,int disabled)
{
 unsigned c=disabled?0x65626bu:WHITE;
 if(selected&&!disabled) {fill(a-20,b+3,7,67,PINK,255);c=WHITE;}
 label(a,b,name,64,c,560);if(!disabled)hit(a-25,b-8,590,83,id);
}
static void description(size_t n,char *out,size_t cap)
{
 const char *id=definitions[n].id;
 if(n<24)snprintf(out,cap,"%s",words("Derrota o encontro final desta fase em Original Mode.","Defeat this stage's final encounter in Original Mode."));
 else if(n<30)snprintf(out,cap,"%s",words("Completa esta rota em Original Mode. Consulta o guia para os percursos completos.","Complete this route in Original Mode. See the guide for the full paths."));
 else if(n<34)snprintf(out,cap,"%s",words("Conclui The Solarium nesta dificuldade. Desbloqueia também as inferiores.","Finish The Solarium at this difficulty. Lower difficulties also unlock."));
 else if(!strcmp(id,"recruit_spinal"))snprintf(out,cap,"%s",words("Termina Low Levels, derrota Pang e ocupa um novo trono.","Complete Low Levels, defeat Pang and occupy a new throne."));
 else if(!strcmp(id,"recruit_rondo"))snprintf(out,cap,"%s",words("Desbloqueia a Arena naturalmente com o Bad Ending. O código de Arcade não conta.","Unlock Arena naturally with the Bad Ending. The Arcade code does not count."));
 else if(!strcmp(id,"sax_pacifist"))snprintf(out,cap,"%s",words("Conclui Central Park depois de encontrar o saxofonista, sem o matar.","Clear Central Park after meeting the saxophonist, without killing him."));
 else if(!strcmp(id,"block_888"))snprintf(out,cap,"%s",words("Conclui Block 888 em Original Mode.","Clear Block 888 in Original Mode."));
 else if(!strcmp(id,"recruit_lektra"))snprintf(out,cap,"%s",words("Encontra a passagem secreta de Powder-Zone e recruta L.Ektra.","Find Powder-Zone's secret passage and recruit L.Ektra."));
 else if(!strcmp(id,"recruit_baba"))snprintf(out,cap,"%s",words("Encontra a passagem secreta de The Docks e recruta Ba Ba.","Find The Docks' secret passage and recruit Ba Ba."));
 else if(!strcmp(id,"first_throne"))snprintf(out,cap,"%s",words("Aceita um trono vazio no final de uma rota.","Accept an empty throne at the end of a route."));
 else snprintf(out,cap,"%s",words("Encontra e entra nesta área secreta em Original Mode.","Find and enter this secret area in Original Mode."));
}

const char *pc_frontend_translate(const char *s)
{
 static const struct {const char *en,*pt;} map[]={
  {"Game","Jogo"},{"Video","Vídeo"},{"Sound","Som"},{"Controls","Controlos"},{"Scum!","Extras"},{"Console","Consola"},{"Help","Ajuda"},
  {"Enable side overlay","Ativar overlay lateral"},
  {"16:9 scenery (experimental - may have visual defects)","Cenário 16:9 (experimental - pode ter defeitos visuais)"},
  {"Pause","Pausa"},{"Soft Reset","Reiniciar jogo"},{"Console Reset","Reiniciar consola"},{"Quit","Sair"},{"Full screen","Ecrã inteiro"},
  {"Mute","Sem som"},{"Controls screen","Configurar controlos"},{"Menu bar","Menu"},{"Menu bar in a window","Barra de menu na janela"},
  {"Next filter","Filtro seguinte"},{"Next aspect ratio","Proporção seguinte"},{"The cart's sprite limits","Limites originais de sprites"},
  {"Renderer, from the next start","Renderização, no próximo arranque"},{"Vsync, from the next start","Vsync, no próximo arranque"},
  {"Renderer","Renderização"},{"Health: no damage","Vida: sem dano"},{"Pills: a Blu pill is not spent","Pílulas: Blu ilimitado"},{"Lives: a death is not spent","Vidas ilimitadas"},
  {"Attract Only","Só demonstração"},{"Off","Desligado"},{"On","Ligado"},{"Multiplayer","Multijogador"},{"Stick Only","Só arcade stick"},
  {"Soft Reset, for these","Reiniciar para aplicar"},{"CPU MATE","CPU MATE"},{"CPU MATE: when players join","CPU MATE: ao entrar um jogador"},
  {"Keys","Teclas"},{"About","Sobre"},{"Local achievements","Conquistas locais"},{"Bosses","Chefes"},{"Routes","Rotas"},
  {"Endings and milestones","Finais e marcos"},{"Secrets and challenges","Segredos e desafios"},{"4:3 (television)","4:3 (televisão)"},
  {"Original (Pocket)","Original (Pocket)"},{"Corrected (Pocket)","Corrigido (Pocket)"},{"Square pixels","Píxeis quadrados"},
  {"3-Player Mode","Modo de 3 jogadores"},{"Consoles","Consolas"},{"Mega CD units","Unidades Mega CD"}
  ,{"CONTROLS","CONTROLOS"},{"Player 1","Jogador 1"},{"Player 2","Jogador 2"},{"Player 3","Jogador 3"},{"Program keys","Programa"},
  {"Pad","Comando"},{"Buttons","Botões"},{"Stick","Analógico"},{"Dead zone","Zona morta"},{"ACTION","AÇÃO"},{"KEYBOARD","TECLADO"},
  {"JOYSTICK (by number)","JOYSTICK (número)"},{"PAD","COMANDO"},{"Up","Cima"},{"Down","Baixo"},{"Left","Esquerda"},{"Right","Direita"},
  {"3-button pad","Comando de 3 botões"},{"6-button pad","Comando de 6 botões"},{"6-button pad only","Só comando de 6 botões"},
  {"press a button on the pad for this player","prime um botão no comando deste jogador"},
  {"the left stick moves as the D-pad too","analógico esquerdo também move"},{"the right stick moves as the D-pad too","analógico direito também move"},{"both sticks move as the D-pad too","ambos os analógicos também movem"},
  {"Left/Right or Tab: the page. Down: into it","Esq/Dir ou Tab: página. Baixo: entrar"},{"Left/Right: change it","Esq/Dir: alterar"},
  {"Enter: set it. Del: clear it. Left/Right: column","Enter: definir. Del: limpar. Esq/Dir: coluna"},
  {"Enter: back to the defaults, for this page only","Enter: repor esta página"},{"Press the key now. Esc: leave it as it was","Prime a tecla. Esc: cancelar"},
  {"Press it on the pad now. Esc: leave it as it was","Prime no comando. Esc: cancelar"},
  {"Reset the program keys to the defaults","Repor as teclas do programa"},{"Kept until a Soft Reset or the program ends","Mantido até reiniciar ou sair"},
  {"any pad (none free now)","qualquer comando (todos ocupados)"},{"any pad (none plugged in)","qualquer comando (nenhum ligado)"},
  {"ACHIEVEMENT UNLOCKED","CONQUISTA DESBLOQUEADA"}
  ,{"off","desligado"},{"Sprite limits","Limites sprites"},{"Picture shape","Proporção"},{"Picture filter","Filtro"},
  {"opens and closes this screen","abre e fecha este ecrã"},{"stops the game until pressed again","pausa até premir novamente"},
  {"turns the sound off and on","desliga e liga o som"},{"the cart's sprite limits, or none","limites originais, ou sem limite"},
  {"the next Aspect Ratio shape","proporção seguinte"},{"the next look: sharp, scanlines, CRT, PVM ...","filtro seguinte: sharp, CRT, PVM ..."},
  {"full screen, or a window","ecrã inteiro, ou janela"},{"saves and ends the program","guarda e sai do programa"},
  {"opens the menu bar, and closes it","abre e fecha o menu"},{"Aspect Ratio","Proporção"},{"Look","Filtro"},
  {"Off (unfiltered)","Desligado (sem filtro)"},{"Auto (SDL's choice)","Auto (escolha SDL)"},
  {"Sharp pixels","Píxeis nítidos"},{"Scanlines","Linhas de varrimento"},{"Consumer TV","TV doméstica"},{"PVM / BVM monitor","Monitor PVM / BVM"},{"Curved TV","TV curva"},
  {"Original","Original"},{"Corrected","Corrigida"},{"CPU MATE, with the Mega CD","CPU MATE, com o Mega CD"},
  {"CPU MATE: not with an Unknown CD","CPU MATE: incompatível com CD desconhecido"},{"CPU MATE: needs a Mega CD unit","CPU MATE: precisa de Mega CD"},
  {"Stage Off = first stage; arcade off: Arcade Mode","Fase desligada = início; desliga em Modo Arcade"},
  {"Coins, Attract Only, stage: with On or Multiplayer","Créditos, demonstração e fase: com Arcade ligado"},
  {"Player 3: in the stick's EXT socket","Jogador 3: na entrada EXT do stick"},{"Player 3: in the EA 4-Way Play's socket C","Jogador 3: na entrada C do EA 4-Way Play"},
  {"1 Coin 1 Credit","1 moeda 1 crédito"},{"2 Coins 1 Credit","2 moedas 1 crédito"},{"Inf. Credits (0012)","Créditos infinitos (0012)"}
 };
 static char translated[4][160];static unsigned slot;
 if(!enabled||lang||!s)return s;
 for(size_t i=0;i<definition_count&&i<51;i++)if(!strcmp(s,definitions[i].title))return pt_titles[i];
 for(unsigned i=0;i<sizeof(map)/sizeof(map[0]);i++)if(!strcmp(s,map[i].en))return map[i].pt;
 char *out=translated[slot++%4];
 int n;
 if(sscanf(s,"Reset player %d to the defaults",&n)==1) {snprintf(out,160,"Repor o jogador %d",n);return out;}
 if(sscanf(s,"press a key %d",&n)==1) {snprintf(out,160,"prime uma tecla %d",n);return out;}
 if(sscanf(s,"press it on the pad %d",&n)==1) {snprintf(out,160,"prime no comando %d",n);return out;}
 if(sscanf(s,"press it on a pad %d",&n)==1) {snprintf(out,160,"prime num comando %d",n);return out;}
 if(sscanf(s,"%d%% of a stick's or trigger's travel",&n)==1&&strstr(s,"travel")) {snprintf(out,160,"%d%% do curso do analógico/gatilho",n);return out;}
 if(strstr(s,": close")) {snprintf(out,160,"F10 / Esc: voltar");return out;}
 if(!strncmp(s,"Saved in ",9)) {snprintf(out,160,"Guardado ao fechar os controlos");return out;}
 if(!strncmp(s,"Pad: D-pad moves,",17)) {snprintf(out,160,"Comando: direcional move; B escolhe; Start fecha");return out;}
 if(!strncmp(s,"Volume: ",8)) {snprintf(out,160,"Volume: %s",s+8);return out;}
 if(!strncmp(s,"Filter: ",8)) {snprintf(out,160,"Filtro: %s",pc_frontend_translate(s+8));return out;}
 if(!strncmp(s,"Aspect Ratio: ",14)) {snprintf(out,160,"Proporção: %s",pc_frontend_translate(s+14));return out;}
 if(!strncmp(s,"6-Button pad, player ",20)) {snprintf(out,160,"Comando de 6 botões, jogador %s",s+20);return out;}
 if(!strncmp(s,"Arcade stage: ",14)) {snprintf(out,160,"Fase de Arcade: %s",!strcmp(s+14,"off")?"desligada":s+14);return out;}
 if(!strncmp(s,"Arcade Mode: ",13)) {snprintf(out,160,"Modo Arcade: %s",pc_frontend_translate(s+13));return out;}
 if(!strncmp(s,"Arcade Coins: ",14)) {snprintf(out,160,"Créditos Arcade: %s",pc_frontend_translate(s+14));return out;}
 if(!strncmp(s,"Console: ",9)) {snprintf(out,160,"Consola: %s",s+9);return out;}
 if(!strncmp(s,"Mega CD: ",9)) {snprintf(out,160,"Mega CD: %s",s+9);return out;}
 return s;
}

const char *pc_frontend_translate_ascii(const char *value)
{
 static char buffers[8][900];static unsigned next;
 const unsigned char *s=(const unsigned char*)pc_frontend_translate(value);
 if(!enabled||lang)return (const char*)s;
 char *out=buffers[next++%8];size_t n=0;
 while(*s&&n<898) {
  if(*s==0xc3&&s[1]) {
   unsigned c=s[1];char plain='?';
   if(c>=0x80&&c<=0x85)plain='A';else if(c==0x87)plain='C';else if(c>=0x88&&c<=0x8b)plain='E';
   else if(c>=0x8c&&c<=0x8f)plain='I';else if(c>=0x92&&c<=0x96)plain='O';else if(c>=0x99&&c<=0x9c)plain='U';
   else if(c>=0xa0&&c<=0xa5)plain='a';else if(c==0xa7)plain='c';else if(c>=0xa8&&c<=0xab)plain='e';
   else if(c>=0xac&&c<=0xaf)plain='i';else if(c>=0xb2&&c<=0xb6)plain='o';else if(c>=0xb9&&c<=0xbc)plain='u';
   out[n++]=plain;s+=2;
  } else out[n++]=(char)*s++;
 }
 out[n]=0;return out;
}

void pc_frontend_draw(void *renderer,const PcPicture *picture,int w,int h)
{
 wchar_t file[PATHN];char text[700];SDL_Rect target;
 if(!enabled)return;
 owner=(SDL_Renderer*)renderer;width=w;height=h;nhits=0;
 SDL_SetRenderDrawBlendMode(owner,SDL_BLENDMODE_BLEND);
 if(!active) {
  if(assisted_test) {fill(12,1032,535,38,0x101018,220);label(24,1038,"ASSISTED QA TEST - SEPARATE PROGRESS",18,PINK,520);}
  if(wide_background){fill(12,945,1550,33,0x101018,200);label(24,951,words("16:9 EXPERIMENTAL - algumas salas usam 4:3; podem ocorrer defeitos","EXPERIMENTAL 16:9 - some rooms use 4:3; visual defects may occur"),17,MUTED,1500);}
  if(assisted_test&&qa_status[0]) {fill(12,989,1230,39,0x101018,220);label(24,995,qa_status,19,WHITE,1200);}
  if(SDL_GetTicks64()<notice_until&&notice_index<definition_count) {
   size_t n=notice_index;
   if(!icons[n][1]) {wchar_t id[120];wide(definitions[n].id,id,120);_snwprintf(file,PATHN,L"%ls\\ui\\icons\\unlocked\\%ls.png",program,id);icons[n][1]=load_image(file);}
   fill(1200,865,675,155,0x101018,242);fill(1200,865,6,155,PINK,255);
   image(icons[n][1],1220,879,126,126);
   label(1365,891,words("CONQUISTA DESBLOQUEADA","ACHIEVEMENT UNLOCKED"),24,PINK,490);
   label(1365,937,pc_frontend_translate(definitions[n].title),32,WHITE,490);
  }
  return;
 }
 if(pc_controls_screen_open()||pc_menu_page_open())return;
 if(!wallpaper) {path(file,program,L"ui\\background.jpg");wallpaper=load_image(file);}
 if(!logo) {path(file,program,L"ui\\logo.png");logo=load_image(file);}
 if(ready&&!started) {
  int index=(int)((SDL_GetTicks64()/67)%180);
  if(index!=video_index) { _snwprintf(file,PATHN,L"%ls\\ui\\demo\\frame_%04d.jpg",program,index+1);SDL_Texture *next=load_image(file);if(next) {if(video)SDL_DestroyTexture(video);video=next;}video_index=index; }
  if(video)SDL_RenderCopy(owner,video,NULL,NULL);else if(wallpaper)SDL_RenderCopy(owner,wallpaper,NULL,NULL);
 } else if(started&&picture&&picture->width&&picture->height) {
  if(!game_image||game_w!=(int)picture->width||game_h!=(int)picture->height) {if(game_image)SDL_DestroyTexture(game_image);game_w=picture->width;game_h=picture->height;game_image=SDL_CreateTexture(owner,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,game_w,game_h);}
  if(game_image) {SDL_UpdateTexture(game_image,NULL,picture->rgb,PC_PICTURE_W*4);SDL_RenderCopy(owner,game_image,NULL,NULL);}
 } else if(wallpaper)SDL_RenderCopy(owner,wallpaper,NULL,NULL);
 fill(0,0,1920,1080,0x000000,100);
 /* Render adjacent output pixels to avoid seams at fractional window scales. */
 for(int i=0;i<width;i++) {
  int logical=i*1920/width;
  if(logical>=1340)break;
  int alpha=logical<=800?255:(1340-logical)*255/540;
  SDL_Rect stripe={i,0,1,height};color(0,alpha);SDL_RenderFillRect(owner,&stripe);
 }
 image(logo,64,65,page==HOME?720:420,page==HOME?236:138);
 if(!logo)label(64,85,"PAPRIUM",110,PINK,0);
 label(1600,55,"PT",27,lang?MUTED:WHITE,0);hit(1578,40,75,64,HIT_PT);
 label(1692,55,"EN",27,lang?WHITE:MUTED,0);hit(1675,40,85,64,HIT_EN);
 fill(lang?1687:1595,96,44,3,PINK,255);
 if(assisted_test) {
  label(680,1008,words("TESTE ASSISTIDO · Ativa o teste pessoal do rascunho no RecompLauncher.","ASSISTED TEST · Enable your personal draft test in RecompLauncher."),21,PINK,1160);
 }
 const char *play=ready?started?words("Continuar","Continue"):words("Jogar","Play"):words("Selecionar ROM","Select ROM");
 if(page==HOME) {
  button(HIT_PLAY,68,424,play,chosen==0,preparing);
  button(HIT_OPTIONS,68,530,words("Opções","Options"),chosen==1,!model_ready);
  button(HIT_ACHIEVEMENTS,68,636,words("Conquistas","Achievements"),chosen==2,0);
  if(assisted_test)button(HIT_QA,68,742,words("Teleportes","Teleports"),chosen==3,0);
  button(HIT_ABOUT,68,assisted_test?842:742,words("Sobre","About"),chosen==(assisted_test?4:3),0);
  button(HIT_EXIT,68,945,words("Sair","Exit"),chosen==(assisted_test?5:4),0);
  if(preparing) {
   label(760,830,words("A preparar o teu jogo...","Preparing your game..."),35,WHITE,850);
   fill(760,895,800,4,0x393039,255);fill(760+(int)(SDL_GetTicks64()/5%600),895,200,4,PINK,255);
  } else if(status[0])label(760,840,status,29,prepare_failed?0xffa3bf:WHITE,900);
 } else {
  button(HIT_PLAY,68,332,play,0,!ready);
  button(HIT_OPTIONS,68,438,words("Opções","Options"),page==OPTIONS,!model_ready);
  button(HIT_ACHIEVEMENTS,68,544,words("Conquistas","Achievements"),page==ACHIEVEMENTS,0);
  button(HIT_ABOUT,68,650,words("Sobre","About"),page==ABOUT,0);
  if(assisted_test)button(HIT_QA,68,756,words("Teleportes","Teleports"),page==TELEPORTS,0);
  label(68,938,words("Voltar","Back"),37,WHITE,0);hit(48,922,245,65,HIT_BACK);
 }
 if(page==ACHIEVEMENTS) {
  unsigned unlocked=0;
  for(size_t i=0;i<definition_count;i++) {const PcAchievementRecord *r=profile?pc_achievements_find(profile,definitions[i].id):NULL;if(r&&r->unlocked_at)unlocked++;}
  label(675,120,words("Conquistas","Achievements"),58,WHITE,0);
  snprintf(text,sizeof(text),"%u / %u %s",unlocked,(unsigned)definition_count,words("desbloqueadas","unlocked"));label(680,201,text,30,MUTED,0);
  label(1120,208,words("ALPHA 7.8 · Conquistas por testar em jogo","ALPHA 7.8 · Achievements unverified in real play"),22,PINK,680);
  fill(680,251,1110,4,0x413b46,255);if(definition_count)fill(680,251,(int)(1110*unlocked/definition_count),4,PINK,255);
  for(int slot=0;slot<6;slot++) {
   size_t n=(size_t)ach_page*6+slot;if(n>=definition_count)break;
   int a=675+(slot%3)*384,b=285+(slot/3)*325;
   const PcAchievementRecord *record=profile?pc_achievements_find(profile,definitions[n].id):NULL;int is_open=record&&record->unlocked_at;
   fill(a,b,362,305,0x101018,223);
   if(!icons[n][is_open]) {wchar_t id[120];wide(definitions[n].id,id,120);_snwprintf(file,PATHN,L"%ls\\ui\\icons\\%ls\\%ls.png",program,is_open?L"unlocked":L"locked",id);icons[n][is_open]=load_image(file);}
   image(icons[n][is_open],a+22,b+17,112,112);
   label(a+150,b+34,is_open?words("DESBLOQUEADA","UNLOCKED"):words("BLOQUEADA","LOCKED"),20,is_open?PINK:MUTED,190);
   label(a+21,b+143,!lang&&n<51?pt_titles[n]:definitions[n].title,30,WHITE,322);
   description(n,text,sizeof(text));label(a+21,b+218,text,20,MUTED,322);
  }
  int pages=(int)(definition_count+5)/6;
  label(685,982,words("Anterior","Previous"),27,ach_page?WHITE:MUTED,0);if(ach_page)hit(670,962,180,65,HIT_PREV);
  snprintf(text,sizeof(text),"%d / %d",ach_page+1,pages);label(1190,982,text,27,MUTED,0);
  label(1655,982,words("Seguinte","Next"),27,ach_page+1<pages?WHITE:MUTED,0);if(ach_page+1<pages)hit(1640,962,180,65,HIT_NEXT);
 }
 if(page==TELEPORTS && assisted_test) {
  int rows[64],count=qa_rows(rows),pages=(count+7)/8;size_t total;
  const PcQaDestination *dest=pc_qa_destinations(&total);(void)total;
  label(675,120,words("Teleportes de teste","Test teleports"),54,WHITE,1120);
  label(680,193,words("Escolhe Original Mode e uma personagem. O salto espera pelo início da fase.","Choose Original Mode and a character. Travel waits until live stage gameplay."),23,MUTED,1110);
  const char *groups[]={"Bosses",words("Secretos","Secrets"),words("Recrutar","Recruits"),words("Testes finais","Final trials")};
  for(int g=0;g<PC_QA_GROUP_COUNT;g++){int a=680+g*277;fill(a,245,265,55,qa_group==g?0x60203f:0x171724,245);label(a+14,259,groups[g],25,WHITE,240);hit(a,245,265,55,HIT_QA_GROUP+g);}
  const char *difficulty[]={"F1 Easy","F2 Hard","F3 Very Hard","F4 Paprium"};
  for(int d=0;d<4;d++){int a=680+d*276;label(a,320,difficulty[d],23,qa_difficulty==(unsigned)d?PINK:MUTED,270);hit(a-5,307,270,45,HIT_QA_DIFFICULTY+d);}
  for(int slot=0;slot<8;slot++) {
   int row=qa_page*8+slot;if(row>=count)break;int index=rows[row],b=380+slot*66;
   if(slot==qa_cursor)fill(675,b-5,1120,58,0x2d2330,235);
   snprintf(text,sizeof(text),"%d. %s",slot+1,dest[index].name);label(690,b+7,text,25,dest[index].scene?WHITE:MUTED,900);
   label(1660,b+9,dest[index].scene?words("Ir","Go"):"N/A",24,dest[index].scene?PINK:MUTED,130);
   if(dest[index].scene)hit(675,b-5,1120,58,HIT_QA_GO+index);
  }
  int selected=qa_page*8+qa_cursor;
  if(selected<count)label(680,918,dest[rows[selected]].hint,20,MUTED,1110);
  if(qa_page){label(680,974,words("Anterior","Previous"),23,WHITE,230);hit(670,963,240,40,HIT_PREV);}
  snprintf(text,sizeof(text),"%d / %d",qa_page+1,pages);label(1190,974,text,23,MUTED,0);
  if(qa_page+1<pages){label(1640,974,words("Seguinte","Next"),23,WHITE,180);hit(1625,963,200,40,HIT_NEXT);}
 }
 if(page==OPTIONS) {
  label(675,120,words("Opções","Options"),58,WHITE,0);
  int row=0;
  for(int m=0;m<pc_menu_count();m++)if(pc_menu_on_bar(m)) {
   int b=245+row++*65;
   label(680,b,pc_frontend_translate(pc_menu_title(m)),31,m==option_menu?WHITE:MUTED,240);hit(660,b-8,265,59,HIT_CATEGORY+m);
   if(m==option_menu)fill(660,b+4,4,32,PINK,255);
  }
  int count=pc_menu_items(option_menu),shown=0;
  label(985,211,depth?words("← Voltar à categoria","← Back to category"):pc_frontend_translate(pc_menu_title(option_menu)),27,MUTED,790);
  if(depth)hit(965,195,790,58,HIT_BACK);
  for(int i=option_scroll;i<count&&shown<10;i++,shown++) {
   const char *key;int command,arg;unsigned look;int b=278+shown*64;
   pc_menu_item_info(option_menu,i,&key,&command,&arg,&look);
   if(hover==HIT_SETTING+i||(option_column&&i==option_cursor))fill(970,b-6,825,59,0x2d2330,210);
   if(look&PC_MENU_TICK)label(980,b,"✓",27,PINK,0);
   label(1020,b,pc_frontend_translate(pc_menu_item_label(option_menu,i)),26,look&PC_MENU_GREY?0x68636e:WHITE,720);
   if(look&PC_MENU_OPENS)label(1770,b,"›",28,PINK,0);
   if(!(look&PC_MENU_GREY))hit(970,b-7,850,60,HIT_SETTING+i);
  }
  if(option_scroll>0) {label(990,963,words("Anterior","Previous"),26,WHITE,0);hit(970,949,170,55,HIT_PREV);}
  if(option_scroll+10<count) {label(1620,963,words("Mais opções","More options"),26,WHITE,0);hit(1600,949,220,55,HIT_NEXT);}
 }
 if(page==ABOUT) {
  label(675,135,words("Sobre este projeto","About this project"),58,WHITE,0);
  label(680,220,words("ALPHA 7.8 · Conquistas ainda por testar em jogo","ALPHA 7.8 · Achievements unverified in real play"),24,PINK,1100);
  label(680,270,"Made by Marsupial Solutions LLC:",35,WHITE,1000);
  label(680,332,"bJam, Freya, Isa, Spec and Koalakoa.",34,WHITE,1000);
  label(680,438,"Copyright (C) 2026 Marsupial Solutions LLC.",28,MUTED,1050);
  label(680,487,"GPL-3.0-or-later.",28,MUTED,1050);
  label(680,610,words("Launcher e conquistas por","Launcher and achievements by"),31,WHITE,1000);
  label(680,662,"Cappuccin0PT",57,PINK,1000);
  label(680,795,words("Jogo original: WaterMelon. Extensão local não oficial.","Original game: WaterMelon. Unofficial local extension."),27,MUTED,1000);
 }
 label(64,1050,words("Launcher e conquistas: Cappuccin0PT","Launcher and achievements: Cappuccin0PT"),18,MUTED,0);
 label(1050,1050,"Marsupial Solutions LLC · GPL-3.0-or-later",18,MUTED,0);
 (void)target;(void)video_at;
}

static void show_home(void) {page=HOME;depth=0;option_scroll=0;}
static void choose_file(void);
static void activate(int id)
{
 if(id==HIT_PT||id==HIT_EN) {lang=id==HIT_EN;save_preferences();return;}
 if(id==HIT_EXIT) {pending_actions|=PC_ACTION_QUIT;return;}
 if(id==HIT_QA&&assisted_test) {page=TELEPORTS;qa_page=qa_cursor=0;return;}
 if(id>=HIT_QA_GROUP&&id<HIT_QA_GROUP+PC_QA_GROUP_COUNT&&assisted_test) {qa_group=id-HIT_QA_GROUP;qa_page=qa_cursor=0;return;}
 if(id>=HIT_QA_DIFFICULTY&&id<HIT_QA_DIFFICULTY+4&&assisted_test) {qa_difficulty=(unsigned)(id-HIT_QA_DIFFICULTY);return;}
 if(id>=HIT_QA_GO&&assisted_test) {
  size_t n;const PcQaDestination *d=pc_qa_destinations(&n);unsigned i=(unsigned)(id-HIT_QA_GO);
  if(i<n&&d[i].scene){if(pc_qa_trial(i)&&qa_difficulty==0)qa_difficulty=1;qa_pending=(int)i;snprintf(qa_status,sizeof(qa_status),"Queued: %s. Choose Original Mode and a character.",d[i].name);pc_frontend_resume();}return;
 }
 if(id==HIT_PLAY) {if(preparing)return;if(!ready)choose_file();else pc_frontend_resume();return;}
 if(id==HIT_OPTIONS&&model_ready) {page=OPTIONS;depth=0;option_scroll=option_cursor=option_column=0;for(int m=0;m<pc_menu_count();m++)if(pc_menu_on_bar(m)) {option_menu=m;break;}return;}
 if(id==HIT_ACHIEVEMENTS) {page=ACHIEVEMENTS;ach_page=0;return;}
 if(id==HIT_ABOUT) {page=ABOUT;return;}
 if(id==HIT_BACK) {if(page==OPTIONS&&depth) {option_menu=stack[--depth];option_scroll=0;}else show_home();return;}
 if(id==HIT_PREV) {if(page==ACHIEVEMENTS&&ach_page)ach_page--;else if(page==OPTIONS&&option_scroll>=10)option_scroll-=10;else if(page==TELEPORTS&&qa_page){qa_page--;qa_cursor=0;}return;}
 if(id==HIT_NEXT) {if(page==ACHIEVEMENTS&&(size_t)(ach_page+1)*6<definition_count)ach_page++;else if(page==OPTIONS&&option_scroll+10<pc_menu_items(option_menu))option_scroll+=10;else if(page==TELEPORTS){int rows[64];if((qa_page+1)*8<qa_rows(rows)){qa_page++;qa_cursor=0;}}return;}
 if(id>=HIT_SETTING) {
  int n=id-HIT_SETTING;const char *key;int command,arg;unsigned look;
  if(pc_menu_item_info(option_menu,n,&key,&command,&arg,&look)||look&PC_MENU_GREY)return;
  if(look&PC_MENU_OPENS) {if(depth<16)stack[depth++]=option_menu;option_menu=arg;option_scroll=option_cursor=0;option_column=1;return;}
  if(command==PC_MENU_DO_ACHIEVEMENTS) {page=ACHIEVEMENTS;return;}
  if(command==PC_MENU_DO_ABOUT) {page=ABOUT;return;}
  if(command==PC_MENU_DO_KEYS) {pc_menu_dispatch(PC_MENU_DO_ACTION,PC_ACTION_CONTROLS);return;}
  if(command==PC_MENU_DO_ACTION&&arg==PC_ACTION_PAUSE) {pc_frontend_resume();return;}
  pc_menu_dispatch(command,arg);return;
 }
 if(id>=HIT_CATEGORY) {option_menu=id-HIT_CATEGORY;option_scroll=option_cursor=0;option_column=1;depth=0;}
}
int pc_frontend_event(const void *event,int menu_key)
{
 const SDL_Event *e=(const SDL_Event*)event;if(!enabled)return 0;
 if(e->type==SDL_KEYDOWN&&!e->key.repeat&&((int)e->key.keysym.scancode==menu_key||e->key.keysym.scancode==SDL_SCANCODE_F10)) {
  if(pc_controls_screen_open())pc_controls_screen_ask_close();
  if(pc_menu_page_open())pc_menu_close();
  pc_frontend_toggle();return 1;
 }
 if(!active||pc_controls_screen_open()||pc_menu_page_open())return 0;
 if(e->type==SDL_KEYDOWN) {
  int k=e->key.keysym.scancode;
  if(k==SDL_SCANCODE_F11) {pc_window_toggle_fullscreen();return 1;}
  if(k==SDL_SCANCODE_ESCAPE) {if(page!=HOME)activate(HIT_BACK);else if(started)pc_frontend_resume();return 1;}
  if(k==SDL_SCANCODE_L) {lang=!lang;save_preferences();return 1;}
  if(page==HOME) {
   int count=assisted_test?6:5;
   if(k==SDL_SCANCODE_UP)chosen=(chosen+count-1)%count;
   if(k==SDL_SCANCODE_DOWN)chosen=(chosen+1)%count;
   if(k==SDL_SCANCODE_RETURN||k==SDL_SCANCODE_KP_ENTER||k==SDL_SCANCODE_SPACE) {static const int ids[]={HIT_PLAY,HIT_OPTIONS,HIT_ACHIEVEMENTS,HIT_ABOUT,HIT_EXIT};static const int qa_ids[]={HIT_PLAY,HIT_OPTIONS,HIT_ACHIEVEMENTS,HIT_QA,HIT_ABOUT,HIT_EXIT};activate(assisted_test?qa_ids[chosen]:ids[chosen]);}
  } else if(page==TELEPORTS&&assisted_test) {
   int rows[64],count=qa_rows(rows),shown=count-qa_page*8;if(shown>8)shown=8;
   if(k==SDL_SCANCODE_TAB){qa_group=(qa_group+1)%PC_QA_GROUP_COUNT;qa_page=qa_cursor=0;}
   else if(k==SDL_SCANCODE_UP&&shown)qa_cursor=(qa_cursor+shown-1)%shown;
   else if(k==SDL_SCANCODE_DOWN&&shown)qa_cursor=(qa_cursor+1)%shown;
   else if(k==SDL_SCANCODE_LEFT||k==SDL_SCANCODE_PAGEUP)activate(HIT_PREV);
   else if(k==SDL_SCANCODE_RIGHT||k==SDL_SCANCODE_PAGEDOWN)activate(HIT_NEXT);
   else if(k>=SDL_SCANCODE_F1&&k<=SDL_SCANCODE_F4)qa_difficulty=(unsigned)(k-SDL_SCANCODE_F1);
   else if(k==SDL_SCANCODE_RETURN||k==SDL_SCANCODE_SPACE){if(shown)activate(HIT_QA_GO+rows[qa_page*8+qa_cursor]);}
   else if(k>=SDL_SCANCODE_1&&k<=SDL_SCANCODE_8){int slot=k-SDL_SCANCODE_1;if(slot<shown)activate(HIT_QA_GO+rows[qa_page*8+slot]);}
  } else if(page==OPTIONS) {
   if(k==SDL_SCANCODE_LEFT)option_column=0;
   else if(k==SDL_SCANCODE_RIGHT)option_column=1;
   else if(k==SDL_SCANCODE_RETURN||k==SDL_SCANCODE_KP_ENTER||k==SDL_SCANCODE_SPACE) {
    if(!option_column)option_column=1;else activate(HIT_SETTING+option_cursor);
   } else if(k==SDL_SCANCODE_UP||k==SDL_SCANCODE_DOWN) {
    int step=k==SDL_SCANCODE_UP?-1:1;
    if(option_column) {
     int count=pc_menu_items(option_menu);if(count)option_cursor=(option_cursor+step+count)%count;
     if(option_cursor<option_scroll)option_scroll=option_cursor;
     if(option_cursor>=option_scroll+10)option_scroll=option_cursor-9;
    } else {
     int m=option_menu;
     for(int tries=0;tries<pc_menu_count();tries++) {m=(m+step+pc_menu_count())%pc_menu_count();if(pc_menu_on_bar(m)) {option_menu=m;option_scroll=option_cursor=depth=0;break;}}
    }
   } else if(k==SDL_SCANCODE_PAGEUP)activate(HIT_PREV);
   else if(k==SDL_SCANCODE_PAGEDOWN)activate(HIT_NEXT);
  } else if(k==SDL_SCANCODE_LEFT||k==SDL_SCANCODE_PAGEUP)activate(HIT_PREV);
  else if(k==SDL_SCANCODE_RIGHT||k==SDL_SCANCODE_PAGEDOWN)activate(HIT_NEXT);
  else if(k==SDL_SCANCODE_UP&&page==OPTIONS&&option_scroll)option_scroll--;
  else if(k==SDL_SCANCODE_DOWN&&page==OPTIONS&&option_scroll+10<pc_menu_items(option_menu))option_scroll++;
  return 1;
 }
 if(e->type==SDL_KEYUP)return 1;
 if(e->type==SDL_MOUSEWHEEL) {activate(e->wheel.y>0?HIT_PREV:HIT_NEXT);return 1;}
 if(e->type==SDL_MOUSEMOTION||e->type==SDL_MOUSEBUTTONDOWN) {
  int a,b;pc_window_point(e->type==SDL_MOUSEMOTION?e->motion.x:e->button.x,e->type==SDL_MOUSEMOTION?e->motion.y:e->button.y,&a,&b);hover=0;
  for(int i=0;i<nhits;i++)if(a>=hits[i].r.x&&a<hits[i].r.x+hits[i].r.w&&b>=hits[i].r.y&&b<hits[i].r.y+hits[i].r.h) {hover=hits[i].id;break;}
  if(page==HOME) {if(hover==HIT_PLAY)chosen=0;else if(hover==HIT_OPTIONS)chosen=1;else if(hover==HIT_ACHIEVEMENTS)chosen=2;else if(hover==HIT_QA)chosen=3;else if(hover==HIT_ABOUT)chosen=assisted_test?4:3;else if(hover==HIT_EXIT)chosen=assisted_test?5:4;}
  if(page==TELEPORTS&&hover>=HIT_QA_GO){int rows[64],count=qa_rows(rows);for(int i=qa_page*8;i<count&&i<(qa_page+1)*8;i++)if(rows[i]==hover-HIT_QA_GO)qa_cursor=i%8;}
  if(e->type==SDL_MOUSEBUTTONDOWN&&e->button.button==SDL_BUTTON_LEFT&&hover)activate(hover);
  return 1;
 }
 if(e->type==SDL_CONTROLLERBUTTONDOWN) {
  SDL_Event key;memset(&key,0,sizeof(key));key.type=SDL_KEYDOWN;
  switch(e->cbutton.button) {case SDL_CONTROLLER_BUTTON_DPAD_UP:key.key.keysym.scancode=SDL_SCANCODE_UP;break;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:key.key.keysym.scancode=SDL_SCANCODE_DOWN;break;case SDL_CONTROLLER_BUTTON_A:key.key.keysym.scancode=SDL_SCANCODE_RETURN;break;case SDL_CONTROLLER_BUTTON_B:key.key.keysym.scancode=SDL_SCANCODE_ESCAPE;break;case SDL_CONTROLLER_BUTTON_DPAD_LEFT:key.key.keysym.scancode=SDL_SCANCODE_LEFT;break;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:key.key.keysym.scancode=SDL_SCANCODE_RIGHT;break;default:return 1;}
  return pc_frontend_event(&key,menu_key);
 }
 return 0;
}
int pc_frontend_enabled(void) {return enabled;}
int pc_frontend_active(void) {return enabled&&active;}
int pc_frontend_started(void) {return !enabled||started;}
void pc_frontend_toggle(void) {if(!enabled)return;if(active&&started)active=0;else {active=1;show_home();chosen=0;}}
void pc_frontend_resume(void) {if(!ready)return;started=1;active=0;printf("FRONTEND PLAY/CONTINUE window=%p\n",pc_window_native());fflush(stdout);}
void pc_frontend_bind(PcAchievements *p) {profile=p;}
void pc_frontend_model_ready(void) {model_ready=1;}
void pc_frontend_notice(unsigned index)
{
 if(!enabled||!started||index>=definition_count)return;
 notice_index=index;notice_until=SDL_GetTicks64()+3500;
 pc_audio_play_notification();
}
unsigned pc_frontend_take_actions(void) {unsigned a=pending_actions;pending_actions=0;return a;}

static void start_prepare(const wchar_t *file)
{
 wchar_t backend[PATHN],command[PATHN*3],temp[PATHN],*environment,*at;size_t used=0;
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};STARTUPINFOW si={0};PROCESS_INFORMATION pi={0};
 if(preparing)return;
 path(backend,program,L"tools\\builder\\Paprium.exe");
 if(!exists(backend)) {snprintf(status,sizeof(status),"%s",words("Faltam ficheiros do programa. Extrai o ZIP completo.","Program files are missing. Extract the complete ZIP."));prepare_failed=1;return;}
 /* Fail here if the requested cache cannot be written: the original helper's
    fallback beside its own program must not become a second managed data path. */
 CreateDirectoryW(work_folder,NULL);
 _snwprintf(temp,PATHN-1,L"%ls\\frontend-probe-%lu.tmp",work_folder,(unsigned long)GetCurrentProcessId());temp[PATHN-1]=0;
 HANDLE probe=CreateFileW(temp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,NULL);
 if(probe==INVALID_HANDLE_VALUE) {snprintf(status,sizeof(status),"%s",words("Não é possível escrever na pasta de dados. Verifica as permissões e tenta novamente.","The data folder cannot be written. Check its permissions and try again."));prepare_failed=1;return;}
 CloseHandle(probe);
 path(prepare_log,data_folder,L"prepare.log");HANDLE out=CreateFileW(prepare_log,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
 if(out==INVALID_HANDLE_VALUE||input==INVALID_HANDLE_VALUE) {if(out!=INVALID_HANDLE_VALUE)CloseHandle(out);if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);return;}
 wchar_t *old=GetEnvironmentStringsW();environment=(wchar_t*)calloc(65536,sizeof(wchar_t));
 for(at=old;*at;at+=wcslen(at)+1)if(_wcsnicmp(at,L"LOCALAPPDATA=",13)) {size_t n=wcslen(at)+1;if(used+n<60000) {memcpy(environment+used,at,n*sizeof(wchar_t));used+=n;}}
 FreeEnvironmentStringsW(old);_snwprintf(environment+used,65534-used,L"LOCALAPPDATA=%ls",cache_folder);used+=wcslen(environment+used)+1;environment[used]=0;
 if(file) _snwprintf(command,PATHN*3,L"\"%ls\" --headless --no-play --rom \"%ls\"",backend,file);
 else _snwprintf(command,PATHN*3,L"\"%ls\" --headless --no-play",backend);
 si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=input;si.hStdOutput=out;si.hStdError=out;
 int ok=CreateProcessW(backend,command,NULL,NULL,TRUE,CREATE_NO_WINDOW|CREATE_UNICODE_ENVIRONMENT,environment,program,&si,&pi);
 free(environment);CloseHandle(out);CloseHandle(input);
 if(!ok) {snprintf(status,sizeof(status),"%s",words("Não foi possível preparar o jogo. Consulta prepare.log.","The game could not be prepared. See prepare.log."));prepare_failed=1;return;}
 CloseHandle(pi.hThread);worker=pi.hProcess;worker_job=CreateJobObjectW(NULL,NULL);
 if(worker_job) {JOBOBJECT_EXTENDED_LIMIT_INFORMATION j={0};j.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;SetInformationJobObject(worker_job,JobObjectExtendedLimitInformation,&j,sizeof(j));AssignProcessToJobObject(worker_job,worker);}
 preparing=1;prepare_failed=0;status[0]=0;(void)temp;
}
static void choose_file(void)
{
 OPENFILENAMEW dialog={0};selected_rom[0]=0;dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=(HWND)pc_window_native();
 dialog.lpstrFilter=L"Paprium ROM (*.bin;*.md;*.gen;*.smd)\0*.bin;*.md;*.gen;*.smd\0All files\0*.*\0";
 dialog.lpstrFile=selected_rom;dialog.nMaxFile=PATHN;dialog.lpstrTitle=lang?L"Select your Paprium ROM":L"Selecionar a tua ROM de Paprium";
 dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetOpenFileNameW(&dialog))start_prepare(selected_rom);
}
static int snapshot(const char *filename)
{
 uint32_t *pixels=(uint32_t*)malloc(8192u*4096u*4);int w,h;FILE *f;
 if(!pixels||pc_window_read_screen(pixels,8192*4096,&w,&h)) {free(pixels);return -1;}
 f=fopen(filename,"wb");if(!f) {free(pixels);return -1;}fprintf(f,"P6\n%d %d\n255\n",w,h);
 for(int i=0;i<w*h;i++) {unsigned char rgb[3]={(unsigned char)(pixels[i]>>16),(unsigned char)(pixels[i]>>8),(unsigned char)pixels[i]};fwrite(rgb,1,3,f);}
 fclose(f);free(pixels);return 0;
}
int pc_frontend_bootstrap(int *argc,char ***argv)
{
 static char *args[160];static char paths[6][PATHN*3];static PcPicture blank;
 wchar_t given[PATHN],base[PATHN];char config_why[400];PcConfig config;PcWindowOptions options={0};
 int count=1,hidden=0,preview=0,preview_teleports=0,prepare_only=0,direct_play=0;const char *data_arg=NULL;const char *language_arg=NULL;
 enabled=*argc==1;
 for(int i=1;i<*argc;i++)if(!strcmp((*argv)[i],"--frontend")||!strcmp((*argv)[i],"--prepare-content")||!strcmp((*argv)[i],"--play"))enabled=1;
 if(!enabled)return 0;
 args[0]=(*argv)[0];
 for(int i=1;i<*argc;i++) {
  const char *a=(*argv)[i];
  if(!strcmp(a,"--frontend"))continue;
  if(!strcmp(a,"--prepare-content")) {prepare_only=1;continue;}
  if(!strcmp(a,"--play")) {direct_play=1;continue;}
  if(!strcmp(a,"--achievement-test")) {assisted_test=1;continue;}
  if(!strcmp(a,"--frontend-preview-teleports")) {preview_teleports=1;continue;}
  if(!strcmp(a,"--frontend-data")&&i+1<*argc) {data_arg=(*argv)[++i];continue;}
  if(!strcmp(a,"--frontend-language")&&i+1<*argc) {language_arg=(*argv)[++i];continue;}
  if(!strcmp(a,"--frontend-preview")&&i+1<*argc) {preview_shot=(*argv)[++i];preview=1;continue;}
  if(!strcmp(a,"--frontend-select-rom")&&i+1<*argc) {auto_select=(*argv)[++i];continue;}
  if(!strncmp(a,"--frontend-select-rom=",22)) {auto_select=a+22;continue;}
  if(!strcmp(a,"--hidden-window"))hidden=1;
  if(count<130)args[count++]=(*argv)[i];
 }
 GetModuleFileNameW(NULL,program,PATHN);wchar_t *slash=wcsrchr(program,L'\\');if(slash)*slash=0;
 if(!data_arg) {const char *managed=getenv("RECOMPLAUNCHER_DATA");if(managed&&*managed)data_arg=managed;}
 if(data_arg) {
  wide(data_arg,given,PATHN);DWORD length=GetFullPathNameW(given,PATHN,data_folder,NULL);
  if(!length||length>=PATHN) {fprintf(stderr,"Cannot resolve the data folder path.\n");return 2;}
 } else {GetEnvironmentVariableW(L"LOCALAPPDATA",base,PATHN);path(data_folder,base,L"Paprium PC Local");}
 CreateDirectoryW(data_folder,NULL);
 /* Preparation always owns the original retained cache, even in a QA run.
    The QA profile/config/save/logs are separate and never imported back. */
 path(cache_folder,data_folder,L"cache");CreateDirectoryW(cache_folder,NULL);path(work_folder,cache_folder,L"Paprium PC");
 if(!prepare_only) {
  path(given,data_folder,L"frontend_ui.cfg");FILE *prefs=_wfopen(given,L"rb");
  if(prefs) {char line[200];while(fgets(line,sizeof(line),prefs)) {line[strcspn(line,"\r\n")]=0;if(!strcmp(line,"achievement_test=on"))assisted_test=1;}fclose(prefs);}
  if(assisted_test) {
   wcscpy(base,data_folder);path(data_folder,base,L"achievement-test");
   if(!CreateDirectoryW(data_folder,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS) {fprintf(stderr,"Cannot create separate achievement test data.\n");return 2;}
   const wchar_t *names[]={L"paprium.sav",L"paprium_pc.cfg",L"frontend_ui.cfg"};
   for(unsigned n=0;n<3;n++) {
    wchar_t source[PATHN],destination[PATHN];path(source,base,names[n]);path(destination,data_folder,names[n]);
    if(exists(source)&&!exists(destination)&&!CopyFileW(source,destination,TRUE)) {fprintf(stderr,"Cannot copy test data; normal files were not changed.\n");return 2;}
   }
   path(given,data_folder,L"paprium_pc.cfg");FILE *cfg=_wfopen(given,L"ab");
   if(!cfg) {fprintf(stderr,"Cannot write isolated test configuration.\n");return 2;}
   fputs("\nsave=paprium.sav\narcade_mode=off\narcade_stage=off\n",cfg);fclose(cfg);
   printf("ASSISTED QA TEST: separate save and achievements; health/pills/lives enabled.\nUse personal draft test in RecompLauncher; SDK has no draft-mode query.\n");
  }
 }
 path(rom_file,work_folder,L"paprium.bin");path(dll_file,work_folder,L"pc_game.dll");path(config_file,data_folder,L"paprium_pc.cfg");
 path(achievement_file,data_folder,L"conquistas.dat");path(ui_file,data_folder,L"frontend_ui.cfg");
 if(prepare_only) {
  wchar_t record[PATHN];WIN32_FILE_ATTRIBUTE_DATA before={0},after={0};
  path(record,work_folder,L"build_record.txt");
  int recorded=GetFileAttributesExW(record,GetFileExInfoStandard,&before);
  wchar_t marker[PATHN];path(marker,cache_folder,L"prepared-alpha-7-rl1.txt");DeleteFileW(marker);
  if((auto_select&&!*auto_select)||(!auto_select&&!exists(rom_file))) {fprintf(stderr,"wrong-input game Select your Paprium ROM.\n");return 2;}
  printf("progress 0.05 Checking and preparing your Paprium ROM\n");fflush(stdout);
  /* The original builder already verifies its recipe, ROM and DLL hashes and
     recovers build.tmp/its OS-owned lock. Omit --rom to reuse that checked copy. */
  if(auto_select) {wide(auto_select,given,PATHN);start_prepare(given);}
  else start_prepare(NULL);
  if(!preparing) {fprintf(stderr,"%s\n",status[0]?status:"Preparation could not start. Check the program files and writable data folder.");return 2;}
  while(WaitForSingleObject(worker,1000)==WAIT_TIMEOUT) {printf("progress 0.5 Preparing game code locally\n");fflush(stdout);}
  DWORD code=1;GetExitCodeProcess(worker,&code);CloseHandle(worker);worker=NULL;
  if(worker_job)CloseHandle(worker_job);worker_job=NULL;preparing=0;
  if(code||!exists(rom_file)||!exists(dll_file)||!exists(record)) {
   if(code==3||(!auto_select&&!exists(rom_file)))
    fprintf(stderr,"wrong-input game The ROM is unsupported or unreadable. Select your own supported Paprium ROM. See prepare.log.\n");
   else fprintf(stderr,"Preparation stopped with code %lu. Check prepare.log in the data folder; close another running preparation before retrying.\n",(unsigned long)code);
   return 2;
  }
  FILE *done=_wfopen(marker,L"wb");if(!done)return 2;
  int written=fputs("PapriumPC-Achievements ALPHA 7.8\n",done)>=0;
  if(fclose(done)||!written) {DeleteFileW(marker);return 2;}
  int unchanged=recorded&&GetFileAttributesExW(record,GetFileExInfoStandard,&after)&&
   before.nFileSizeHigh==after.nFileSizeHigh&&before.nFileSizeLow==after.nFileSizeLow&&
   CompareFileTime(&before.ftLastWriteTime,&after.ftLastWriteTime)==0;
  printf(unchanged?"progress 1 Already built\n":"progress 1 Ready to play\n");fflush(stdout);return 1;
 }
 load_notice_sound();
 if(getenv("RL_ACH_TEST")&&!getenv("RL_ACH_TEST_LOG")) {
  char test_log[PATHN*3];path(given,data_folder,L"recomp-sdk-test.log");utf8(given,test_log,sizeof(test_log));_putenv_s("RL_ACH_TEST_LOG",test_log);
 }
 lang=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_PORTUGUESE?0:1;
 FILE *f=_wfopen(ui_file,L"rb");if(f) {char s[256]={0};fread(s,1,255,f);fclose(f);lang=strstr(s,"language=en")!=NULL;side_overlay=strstr(s,"side_overlay=on")!=NULL;wide_background=strstr(s,"widescreen=on")!=NULL;}
 if(language_arg) {lang=!strcmp(language_arg,"en");save_preferences();}
 definitions=pc_achievements_definitions(&definition_count);
 if(preview&&preview_teleports&&assisted_test)page=TELEPORTS;
 char profile_path[PATHN*3];utf8(achievement_file,profile_path,sizeof(profile_path));
 if(!pc_achievements_open(&preview_profile,definitions,definition_count,profile_path,NULL,NULL)) {profile=&preview_profile;pc_achievements_close(&preview_profile);}
 utf8(config_file,paths[2],sizeof(paths[2]));pc_config_defaults(&config);pc_config_load(paths[2],&config,config_why,sizeof(config_why));
 if(!exists(config_file)) {f=_wfopen(config_file,L"wb");if(f) {fputs("save=paprium.sav\nmenu_bar=off\nfilter=sharp\n",f);fclose(f);}}
 options.hidden=hidden;options.scale=3;options.shape=config.shape;options.vsync=config.vsync;options.fullscreen=config.fullscreen;options.want_readback=1;options.renderer=config.renderer;options.test_w=1280;options.test_h=720;options.menu_bar=0;
 if(getenv("RECOMPLAUNCHER_MODE")&&!strcmp(getenv("RECOMPLAUNCHER_MODE"),"bigpicture"))options.fullscreen=1;
 pc_input_before_sdl();if(pc_window_open(&options,config_why,sizeof(config_why))) {fprintf(stderr,"%s\n",config_why);return 2;}
 pc_window_set_title("PAPRIUM · Cappuccin0PT");active=1;blank.width=320;blank.height=224;
 ready=exists(rom_file)&&exists(dll_file);
 if(direct_play&&!ready) {fprintf(stderr,"Prepared game is missing. Run Easy Setup again.\n");pc_window_close();return 2;}
 if(direct_play) {started=1;active=0;}
 if(ready&&!preview)goto prepared;
 if(auto_select) {wide(auto_select,given,PATHN);start_prepare(given);}
 unsigned ticks=0;
 for(;;) {
  SDL_Event e;
  while(SDL_PollEvent(&e)) {
   if(e.type==SDL_QUIT)pending_actions|=PC_ACTION_QUIT;
   else if(e.type==SDL_DROPFILE) {wide(e.drop.file,given,PATHN);start_prepare(given);SDL_free(e.drop.file);}
   else pc_frontend_event(&e,SDL_SCANCODE_F10);
  }
  if(pending_actions&PC_ACTION_QUIT) {if(worker_job)CloseHandle(worker_job);if(worker)CloseHandle(worker);pc_window_close();return 1;}
  if(preparing&&WaitForSingleObject(worker,0)==WAIT_OBJECT_0) {
   DWORD code=1;GetExitCodeProcess(worker,&code);CloseHandle(worker);worker=NULL;if(worker_job)CloseHandle(worker_job);worker_job=NULL;preparing=0;
   if(!code&&exists(rom_file)&&exists(dll_file)) {ready=1;if(!preview)break;}
   else {
   prepare_failed=1;snprintf(status,sizeof(status),"%s",words("ROM não suportada ou preparação falhada. Seleciona novamente. Detalhes em prepare.log.","Unsupported ROM or preparation failed. Select again. Details in prepare.log."));
   if(auto_select&&preview)ticks=0;
   }
  }
  pc_window_present(&blank);
  if(preview&&++ticks>=35&&!preparing) {snapshot(preview_shot);pc_window_close();return 1;}
  SDL_Delay(12);
 }
prepared:
 utf8(rom_file,paths[0],sizeof(paths[0]));utf8(dll_file,paths[1],sizeof(paths[1]));utf8(achievement_file,paths[3],sizeof(paths[3]));
 args[count++]="--rom";args[count++]=paths[0];args[count++]="--game-dll";args[count++]=paths[1];args[count++]="--config";args[count++]=paths[2];args[count++]="--local-achievements";args[count++]=paths[3];
 if(assisted_test) {args[count++]="--cheats";args[count++]="health,pills,lives";args[count++]="--arcade-mode";args[count++]="off";args[count++]="--arcade-stage";args[count++]="off";}
 args[count]=NULL;*argc=count;*argv=args;
 path(given,data_folder,L"session.log");utf8(given,paths[4],sizeof(paths[4]));
 args[count++]="--stall-log";args[count++]=paths[4];
 path(given,data_folder,L"fallback.log");utf8(given,paths[5],sizeof(paths[5]));
 args[count++]="--fallback-log";args[count++]=paths[5];
 args[count]=NULL;*argc=count;*argv=args;
 printf("FRONTEND READY window=%p data=%s entry=%s\n",pc_window_native(),paths[2],direct_play?"play":"menu");fflush(stdout);
 return 0;
}
