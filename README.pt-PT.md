# PapriumPC-Achievements

**Versão: BETA 8.0.**

[English](README.md) · [Créditos](CREDITS.md) · [GPL-3.0-or-later](LICENSE)

Launcher Windows e extensão de conquistas não oficial, baseada no [Paprium on PC de Marsupial Solutions LLC](https://github.com/thekoalakoa/paprium-pc). O nome do projeto mantém-se **PapriumPC-Achievements**.

Foram removidos o menu **Teleportes**, os testes finais preparados e a opção **Assisted achievement test**, incluindo o código que alterava a memória e ativava automaticamente vida, comprimidos e vidas infinitas. A preferência antiga `achievement_test=on` é ignorada.

Os saves normais, o progresso e os 51 identificadores de conquistas mantêm-se. As pastas antigas `achievement-test/` ficam preservadas e não são importadas para a partida normal. Segundo o responsável pelo projeto, o conjunto de conquistas foi aceite após os testes.

## Como jogar

1. Descarrega o ZIP Windows x64 em [Releases](https://github.com/Cappuccin0PT/PapriumPC-Achievements/releases) e extrai a pasta completa.
2. Abre `Paprium.exe`, seleciona a tua própria ROM suportada e carrega em Jogar. A ROM não precisa de ficar na raiz.
3. **F10** abre Continuar, Opções, Conquistas, Sobre e Sair na mesma janela.
4. No RecompLauncher, a instalação normal e a configuração fácil usam este mesmo launcher. O cache local é reutilizado após atualizações.

A interface inclui PT/EN, ícones, progresso local, avisos de desbloqueio e som local opcional. O vídeo de fundo do menu Jogar passa a ter 60 segundos, mantendo 15 imagens por segundo. O SDK usa as regras normais de elegibilidade do RecompLauncher; o histórico e os saves carregados mantêm o tratamento próprio. Cheats, comandos de teste e fases forçadas continuam excluídos/Casual. Os cheats manuais do port original mantêm-se, mas bloqueiam as conquistas normais.

O **16:9 continua experimental e desligado por defeito**. Algumas salas usam 4:3 e podem existir defeitos de cenário/sprites. Usa 4:3 para a apresentação original. Esta versão não altera o renderer nem as mecânicas do jogo.

Os dados standalone mantêm-se em `%LOCALAPPDATA%\Paprium PC Local`; no RecompLauncher, na pasta de dados existente. Só Windows nativo foi testado.

## Créditos

**Made by Marsupial Solutions LLC: bJam, Freya, Isa, Spec and Koalakoa.**

**Copyright (C) 2026 Marsupial Solutions LLC. GPL-3.0-or-later.**

**Launcher e conquistas por [Cappuccin0PT](https://github.com/Cappuccin0PT).**

Paprium, a ROM, o nome, o logótipo, as personagens e a arte pertencem aos respetivos titulares, incluindo WaterMelon. Não são relicenciados sob GPL. O histórico e os avisos dos autores originais foram preservados; esta extensão não implica o seu apoio oficial.

O ZIP não inclui ROM, DLL gerada do jogo, saves ou progresso pessoal. Inclui código correspondente, dependências e licenças. Ver [créditos completos](CREDITS.md), [guia de build](docs/BUILD.md), [integração RecompLauncher](docs/RECOMPLAUNCHER.md), [guia de conquistas em inglês](ACHIEVEMENTS_GUIDE_EN.txt) e [guia português](GUIA_CONQUISTAS_PT.txt).
