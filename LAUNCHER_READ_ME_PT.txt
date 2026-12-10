PAPRIUM PC - LAUNCHER LOCAL r7
10 de dezembro de 2026

CRÉDITOS
Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.
Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.
Launcher e conquistas por Cappuccin0PT.
Jogo e arte originais: WaterMelon. Extensão local não oficial.

COMEÇAR
1. Extrai o ZIP completo para uma pasta com permissão de escrita.
2. Abre pc_port.exe. Mantém este nome: a DLL gerada depende dele.
3. No primeiro arranque, escolhe Selecionar ROM e indica a tua ROM de Paprium.
   Também podes arrastar a ROM para a janela de seleção.
   Não precisas de colocar a ROM na raiz do programa.
4. Aguarda a preparação inicial. É feita pelo construtor original, em segundo
   plano, sem abrir outra janela de jogo. A ROM não está incluída neste pacote.
5. Quando aparecer Jogar, o vídeo de fundo fica em ciclo. Prime Jogar para
   começar. A demonstração não executa a partida nem atribui conquistas.

MENU
- F10 abre/fecha o menu durante a partida; Continuar regressa ao jogo.
- Opções reúne jogo, vídeo, som, controlos, extras e definições de consola.
- Em Opções > Vídeo > Ativar overlay lateral podes ligar a arte das margens.
  Por defeito fica desligada, com as margens a preto. A escolha fica guardada.
  Só aparece a arte lateral: sem moldura cinzenta e sem o efeito CRT da imagem
  de referência. Os filtros do jogo continuam a ser escolhidos separadamente.
- Conquistas mostra os ícones, condições resumidas e progresso local.
- Novos desbloqueios tocam o som enviado, com o volume/silenciar do jogo.
  O som está em ui/achievement-unlock.wav e não toca ao consultar a galeria.
- Sobre identifica os autores e a licença.
- PT / EN no canto superior direito muda a interface. A tecla L também muda
  o idioma enquanto o menu está aberto. O idioma fica guardado.
- Rato: clica nas opções. Teclado: Cima/Baixo e Enter; Esc volta atrás.
- Em Opções, Esquerda/Direita alterna entre categorias e definições.
  Page Up/Page Down muda a página de uma lista longa.
- Nas conquistas, Esquerda/Direita muda a página. O menu do jogo também aceita
  direcional e A/B de comandos SDL compatíveis.
- F11 alterna ecrã inteiro. O jogo original mantém os seus próprios idiomas.

DADOS LOCAIS
São guardados em %LOCALAPPDATA%\Paprium PC Local:
  paprium.sav          gravação do jogo
  paprium_pc.cfg       opções e controlos
  conquistas.dat      conquistas
  frontend_ui.cfg     idioma e overlay lateral
  cache\Paprium PC    cópia normalizada da ROM e código gerado localmente
  prepare.log         relatório da preparação da ROM
Este pacote não apaga nem substitui os dados da instalação original ou da
versão de teste r4. Não contém saves nem progresso pessoal.
Para continuar o progresso r4, fecha ambas as versões, faz uma cópia de
segurança e copia paprium.sav e conquistas.dat de test-data da versão r4
para %LOCALAPPDATA%\Paprium PC Local. Não copies por cima da instalação original.

CONQUISTAS
51 objetivos locais. Consulta GUIA_CONQUISTAS_PT.txt ou ACHIEVEMENTS_GUIDE_EN.txt.
Joga Original Mode sem cheats nem seleção forçada de fases. Os desbloqueios
naturais contam; flags antigas do save não atribuem conquistas retroativamente.
Rondo exige o desbloqueio natural da Arena; o código de Arcade não conta.
O vídeo do menu não altera o save nem o perfil de conquistas.
É uma versão experimental: vários chefes, rotas e recrutamentos precisam de
validação numa campanha real. Os testes automáticos não substituem esse teste.
Quatro retratos de chefes ainda usam símbolos das fases; ver UI_ASSET_SOURCES.txt.
Não existe sincronização com RecompLauncher ou RetroAchievements nesta versão.

FICHEIROS
Mantém ui, builder, SDL2.dll e os restantes ficheiros ao lado de pc_port.exe.
O construtor original e os respetivos avisos/licenças estão em builder.
As licenças estão em licences. O código modificado está no arquivo source.zip;
o patch separado também está incluído. A ROM e a DLL do jogo não são distribuídas.
