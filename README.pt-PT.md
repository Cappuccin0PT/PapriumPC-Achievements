# PapriumPC-Achievements

**Código em desenvolvimento: prévia Windows BETA 9.2.1 e protótipo Linux nativo.**
O launcher do Windows abre sem bordas por predefinição. Usa **F11** para alternar entre o modo sem bordas e a janela normal. A escolha fica guardada.

No Windows, ativa **Opções > Som > VU Meter e nome da música** para ver o título e as 13 barras em pixel art no canto inferior esquerdo. A opção vem desligada por predefinição.

**O modo online é experimental.** Usa a mesma versão Windows nos dois computadores.
Consulta o [guia Linux](docs/LINUX.md) e o [online experimental Windows](docs/ONLINE.md).

[English](README.md) · [Créditos](CREDITS.md) · [GPL-3.0-or-later](LICENSE)

Launcher e extensão de conquistas não oficial, baseada no [Paprium on PC de Marsupial Solutions LLC](https://github.com/thekoalakoa/paprium-pc). O nome do projeto mantém-se **PapriumPC-Achievements**. A versão de desenvolvimento Windows continua a ser BETA 9.2.1; o Linux ainda não tem uma versão de distribuição própria.

Foram removidos o menu **Teleportes**, os testes finais preparados e a opção **Assisted achievement test**, incluindo o código que alterava a memória e ativava automaticamente vida, comprimidos e vidas infinitas. A preferência antiga `achievement_test=on` é ignorada.

Os saves normais, o progresso e os 51 identificadores de conquistas mantêm-se. As pastas antigas `achievement-test/` ficam preservadas e não são importadas para a partida normal. Segundo o responsável pelo projeto, o conjunto de conquistas foi aceite após os testes.

## Como jogar

1. Descarrega o ZIP Windows x64 em [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases) e extrai a pasta completa.
2. Abre `Paprium.exe`, seleciona a tua própria ROM suportada e carrega em Jogar. A ROM não precisa de ficar na raiz.
3. **F10** abre Continuar, Opções, Conquistas, Sobre e Sair na mesma janela.
4. No RecompLauncher, a instalação normal e a configuração fácil usam este mesmo launcher. O cache local é reutilizado após atualizações.

A interface inclui PT/EN, ícones, progresso local, avisos de desbloqueio e som local opcional. O vídeo de fundo do menu Jogar passa a ter 60 segundos, mantendo 15 imagens por segundo. O SDK usa as regras normais de elegibilidade do RecompLauncher; o histórico e os saves carregados mantêm o tratamento próprio. Cheats, comandos de teste e fases forçadas continuam excluídos/Casual. Os cheats manuais do port original mantêm-se, mas bloqueiam as conquistas normais.

O **16:9 continua experimental e desligado por defeito**. Algumas salas usam 4:3 e podem existir defeitos de cenário/sprites. Usa 4:3 para a apresentação original. Esta versão não altera o renderer nem as mecânicas do jogo.

No Windows, o arranque direto usa `recompdata` junto a `Paprium.exe`. O RecompLauncher continua a indicar a pasta de dados. Guarda uma cópia de `recompdata` antes de apagar ou substituir a instalação. Não partilhes esta pasta com terceiros.

Se a pasta padrão ainda não tiver um perfil, o launcher move os dados reconhecidos de `%LOCALAPPDATA%\Paprium PC Local`. Na ausência destes dados, procura a versão antiga em `%LOCALAPPDATA%\Paprium PC` e recompila a partir da ROM em vez de usar a DLL antiga. A barra «Atualizar» só aparece durante a migração. Perfis existentes e pastas personalizadas ficam separados. Se a operação for interrompida, abre novamente o launcher para retomar.

## Linux nativo em desenvolvimento

O código inclui um protótipo Linux x86-64 com SDL3 e apresentação Vulkan por defeito, além de alternativas OpenGL e Software. Partilha as 51 regras de conquistas e o firmware com o Windows e funciona sem Wine ou Proton. Inclui launcher PT/EN, F10, opções, áudio, comandos e saves locais.

Ainda precisa da pasta completa de desenvolvimento e de recursos preparados localmente. Não é um instalador autónomo nem um pacote Easy Setup validado. O online Linux fica para depois; uma campanha completa, o RecompLauncher com conta real e o Steam Deck continuam por validar. Consulta [compilação e limitações Linux](docs/LINUX.md).

Os dados Linux usam normalmente `~/.local/share/Cappuccin0PT/PapriumPC-Achievements/`, com prioridade para `--frontend-data` ou `RECOMPLAUNCHER_DATA` quando definidos. Os perfis Windows não são migrados automaticamente.

## Créditos

**Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.**

**Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.**

**Launcher, conquistas e adaptação Linux nativa por [Cappuccin0PT](https://github.com/Cappuccin0PT).**

Paprium, a ROM, o nome, o logótipo, as personagens e a arte pertencem aos respetivos titulares, incluindo WaterMelon. Não são relicenciados sob GPL. O histórico e os avisos dos autores originais foram preservados; esta extensão não implica o seu apoio oficial.

O ZIP não inclui ROM, DLL gerada do jogo, saves ou progresso pessoal. Inclui código correspondente, dependências e licenças. Ver [créditos completos](CREDITS.md), [guia de build](docs/BUILD.md), [integração RecompLauncher](docs/RECOMPLAUNCHER.md), [guia de conquistas em inglês](ACHIEVEMENTS_GUIDE_EN.txt) e [guia português](GUIA_CONQUISTAS_PT.txt).
