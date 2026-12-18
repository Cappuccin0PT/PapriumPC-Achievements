# PapriumPC-Achievements para Linux x86-64

**Protótipo nativo em desenvolvimento, sem release Linux.** Este guia descreve
um workspace completo com recursos preparados localmente. Clonar o Git por si
só não fornece o jogo, a biblioteca traduzida ou os recursos privados. O online
Linux fica para depois. A distribuição binária Windows existente mantém-se.

Na raiz do repositório, com as dependências abaixo preparadas, podes usar:

```sh
PAPRIUM_ROM="/caminho/paprium.bin" sh tools/run_linux.sh
```

O script compila se o executável ou a biblioteca traduzida ainda não existirem.
Com a build pronta, também aceita `--select-rom`, `--headless` e `--test-video`.

Se recebeste a pasta privada completa com o atalho adicional, na pasta que
contém este projeto e o arquivo podes executar `sh ./Jogar-Linux.sh`.
O script procura a ROM .bin preservada. Para escolher manualmente, executa
`./Jogar-Linux.sh --select-rom` com o programa já compilado. Para indicar um caminho
podes usar `PAPRIUM_ROM="/caminho/paprium.bin" ./Jogar-Linux.sh`.
A imagem deve corresponder aos 8 MiB e ao SHA-256 das regras da prévia 8.2.
O executável também pode abrir diretamente através de `out/linux/Paprium`.

## Launcher e controlos

O launcher usa o logótipo, os 900 fotogramas da demonstração e os ícones da prévia Windows.
Abre **Opções** no launcher ou durante o jogo com F10. Usa Q/E, Tab, LB/RB ou o rato
para mudar de separador. As setas verticais escolhem a opção e as horizontais mudam
o valor. Enter confirma. As opções são guardadas em linux_ui.cfg.

- **Jogo** inclui pausa, Soft Reset, Console Reset, idioma e sair. Para sair da pausa,
  prime uma tecla ou um botão. Soft Reset reinicia o jogo e o cartucho mantendo o save.
  Console Reset simula o botão da consola e mantém a memória. Durante o arranque ou o
  minijogo inicial pode bloquear, tal como na consola. Nesse caso usa F10 e Soft Reset.
- **Vídeo** inclui cenários 16:9 experimentais, ecrã inteiro, limites de sprites,
  VSync e proporções 4:3, píxeis quadrados, original e corrigida. O patch 16:9
  amplia o cenário em salas compatíveis e usa a proporção escolhida nas restantes.
  Os filtros são Off (escala inteira), Sharp pixels, Scanlines, Consumer TV, PVM/BVM
  e Curved TV. Os efeitos CRT são aproximações calculadas na CPU.
  Vulkan é a predefinição. OpenGL e Software são alternativas. Fecha e reabre o
  programa para mudar de renderizador. O menu indica o renderizador ativo.
- **Som** inclui silêncio e volume a 25, 50, 75 ou 100%. A saída é estéreo a 48 kHz.
- **Scum!** inclui saúde, comprimidos, vidas, modo Arcade, créditos, demonstração,
  fase (1 a 25), seis botões por jogador e três jogadores. Arcade On ou Multiplayer
  permite selecionar a fase e os créditos. Shift direito ou o clique no analógico
  direito de P1 insere uma moeda. O jogo pode ignorar a primeira. Créditos infinitos
  provocam o ecrã 0012 do jogo. Usa Soft Reset para aplicar alterações às portas e
  interruptores de Arcade. Cheats ou fase forçada desativam conquistas nessa sessão.
  Para voltar a jogar com conquistas, desliga essas opções e reabre o programa.
- **Consola** permite escolher o modelo, Mega CD, 32X e CPU MATE. Aplica-se no
  arranque ou com Soft Reset. CPU MATE precisa de uma unidade Mega CD reconhecida e
  de little_man_firmware.bin da prévia 8.2. Alguns modelos não aceitam unidades externas.

| Ação | Teclado | Comando SDL3 com disposição Xbox |
|---|---|---|
| Mover | Setas | Direcional ou analógico esquerdo |
| A / B / C | Z / X / C | X / A / B |
| X / Y / Z | A / S / D | LB / Y / RB |
| Start | Enter | Start |
| Menu durante o jogo | F10 ou Esc | Back / View |
| Selecionar no menu | Enter | A ou Start |
| Voltar no menu | Esc | B |
| Mudar opção ou página | Esquerda e direita | Direcional |

O teclado e o primeiro comando controlam P1. O segundo comando controla P2 e o terceiro controla P3 nos modos compatíveis.
O rato também permite escolher os botões do menu.
O online e a configuração personalizada dos botões ficam de fora desta versão.

## Progresso e RecompLauncher

Em modo autónomo, SDL_GetPrefPath usa normalmente
`~/.local/share/Cappuccin0PT/PapriumPC-Achievements/`, respeitando XDG_DATA_HOME.
`--frontend-data DIR` tem prioridade sobre RECOMPLAUNCHER_DATA e a pasta autónoma.
O terminal mostra a pasta efetiva. Não há migração automática dos perfis do Windows.

- `paprium.sav` guarda os 8 KiB da memória do cartucho quando esta muda. Não é uma gravação instantânea.
  O código original mantém uma cópia .bak do save válido anterior na primeira substituição.
- `conquistas.dat` contém o progresso local das 51 conquistas. O ficheiro .lock impede dois escritores.
- `linux_ui.cfg` guarda as definições dos cinco separadores.

O manifesto local encontra-se em `out/linux/recomplauncher.json`. Usa a pasta
`out/linux` como instalação de desenvolvimento já compilada. O SDK lê RL_SESSION
e comunica desbloqueios atuais, históricos e carregamento de saves.
O teste por socket Unix usa o SDK real com um recetor de teste. A aplicação
RecompLauncher, Easy Setup e a sincronização com uma conta não foram validados.
Esta pasta depende do restante projeto e contém código derivado da tua ROM e o seu caminho.
Mantém-na privada.

## Compilação e testes a partir da raiz do projeto

Requer GCC, glibc, Python 3 com NumPy, pkg-config, SDL3 3.4+, OpenSSL/libcrypto,
PangoCairo, libturbojpeg 3, cabeçalhos de desenvolvimento e um driver Vulkan.
Mantém as pastas irmãs paprium-pocket-reference e Paprium_PC_0.1.0, os recursos ui
e o tradutor com rules.json em out/beta82-online-preview/PapriumPC-Achievements/tools/builder/tools.

```sh
python3 targets/linux/build.py ../_Arquivo/Dados_preservados/f9192ac55b915ac6/paprium.bin
PAPRIUM_ROM="/caminho/paprium.bin" sh tools/run_linux.sh --headless 3600
PAPRIUM_ROM="/caminho/paprium.bin" sh tools/run_linux.sh --test-video 540
python3 tests/linux_native.py
sh tests/linux_session.sh
```

Os modos headless e test-video não abrem o perfil normal. O teste de sessão
usa um executável separado com eventos SDL e uma alteração simulada à memória
do cartucho num perfil temporário. Os testes de conquistas são sintéticos.
Os comandos físicos e os 51 desbloqueios durante partidas completas ainda precisam de validação.
